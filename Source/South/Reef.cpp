#include "Reef.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Canvas.h"
#include "SceneView.h"
#include "Engine/Engine.h"
#include "Engine/TextureCube.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/Archive.h"
#include "Async/Async.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Math/UnrealMathUtility.h"

using Pt = FVector2D;
using V3 = FVector;
using Mat = UMaterialInstanceDynamic;
using Mesh = UProceduralMeshComponent;
using Col = FLinearColor;
constexpr double Deg = 57.295779513;
static Pt Dir(double a)
{
    return {sin(a), cos(a)};
}
static double Angle(Pt p)
{
    return atan2(p.X, p.Y);
}
static double Turn(double a)
{
    return atan2(sin(a), cos(a));
}
static double Sat(double n)
{
    return FMath::Clamp(n, 0., 1.);
}
static double Mix(double a, double b, double k)
{
    return a + (b - a) * Sat(k);
}
static double Damp(double a, double b, double k, double dt)
{
    return Mix(a, b, 1 - exp(-dt * k));
}
static V3 W(Pt p, double z)
{
    return {p.Y * 100, p.X * 100, z * 100};
}
static Pt Closest(Pt p, Pt a, Pt b)
{
    Pt d = b - a;
    return a + d * Sat(((p - a) | d) / FMath::Max(.00001, d.SizeSquared()));
}
static FString ContentFile(FString s)
{
    return FPaths::ProjectContentDir() / TEXT("Drive") / s;
}
static TArray<uint8> Bytes(FString s)
{
    TArray<uint8> v;
    if (!FFileHelper::LoadFileToArray(v, *ContentFile(s)))
        UE_LOG(LogTemp, Error, TEXT("Cannot read %s"), *s);
    return v;
}
struct Reader
{
    const uint8* p;
    template <class T> T get()
    {
        T a;
        FMemory::Memcpy(&a, p, sizeof(T));
        p += sizeof(T);
        return a;
    }
    int i() { return get<int>(); }
    double f() { return get<float>(); }
    Pt pt()
    {
        double x = f();
        return {x, f()};
    }
};
struct Vertex
{
    float x, y, z, nx, ny, nz, u, v;
    uint8 r, g, b, a, metal, rough, res1, res2;
};
struct Part
{
    int mat, n, ni;
    const Vertex* v;
    const uint32* idx;
    int offset = 0;
    Part(int materialID, int vertices, int indices, int start)
        : mat(materialID), n(vertices), ni(indices), v(nullptr), idx(nullptr), offset(start) {}
    Part(Reader& r)
    {
        mat = r.i();
        n = r.i();
        ni = r.i();
        v = (const Vertex*)r.p;
        r.p += sizeof(Vertex) * n;
        idx = (const uint32*)r.p;
        r.p += 4 * ni;
    }
};
struct Placement
{
    int model;
    FTransform transform;
};
struct Tile
{
    Pt center;
    TArray<Part> geo;
    TArray<Placement> plants;
    Mesh* live = nullptr;
};
struct Vehicle
{
    USceneComponent* root = nullptr;
    Mat* paint = nullptr;
    Mat* factory[5] = {};
    Mat* glass = nullptr;
    Mat* tail = nullptr;
    Mesh* wheels[4] = {};
};
enum Screen
{
    Showroom,
    Open,
    Atlas,
    Break,
    Photo,
    Podium
};
struct RunState
{
    Pt pos = Pt(-8, -358);
    double yaw = .028, course = .028, speed = 0, steer = 0, spin = 0, n2 = 0, clean = 0, air = 0, flight = 0,
           elapsed = 0, slide = 0, skill = 0, chain = 0, bank = 0;
    int gate = 1, gear = 1, variant = 0;
    bool drifting = false, boost = false, waitForBoostRelease = false, charging = false;
    static constexpr double SteadySeconds = 2.;
    bool nitroFull() const { return n2 >= 100.; }
    const TCHAR* nitroHint(bool keyboardFlight) const
    {
        if (flight > 0) return TEXT("飞行中");
        if (boost) return TEXT("氮气加速");
        if (waitForBoostRelease) return TEXT("松开再按");
        if (nitroFull()) return keyboardFlight ? TEXT("F   飞行") : TEXT("氮气已满");
        if (!charging) return TEXT("前进充能");
        if (drifting) return TEXT("漂移充能");
        return clean >= SteadySeconds ? TEXT("平稳加成") : TEXT("行驶充能");
    }
};
struct Stage
{
    FString name, kind;
    TArray<Pt> path;
    double goal;
    TArray<double> lengths;
    double length = 0;
    TArray<double> pacer;
    double progress(double t) const
    {
        if (t <= 0)
            return 0;
        if (t >= goal)
            return length;
        int lo = 0, hi = pacer.Num() - 1;
        while (hi - lo > 1)
        {
            int mid = (lo + hi) / 2;
            if (pacer[mid] > t)
                hi = mid;
            else
                lo = mid;
        }
        return Mix(lo, FMath::Min(double(hi), length), (t - pacer[lo]) / (pacer[hi] - pacer[lo]));
    }
    Pt at(double d) const
    {
        for (int i = 1; i < path.Num(); i++)
            if (d <= lengths[i])
                return FMath::Lerp(path[i - 1], path[i],
                                   Sat((d - lengths[i - 1]) / FMath::Max(.01, lengths[i] - lengths[i - 1])));
        return path.Last();
    }
};
struct Road
{
    Pt a, b;
    double width;
};
struct Barrier
{
    Pt a, b;
    double radius, h;
};
struct FDrive
{
    AReefHUD* hud;
    APlayerController* pc;
    UWorld* world;
    ACameraActor* cam = nullptr;
    AActor* set = nullptr;
    USceneComponent* anchor = nullptr;
    UDirectionalLightComponent* sun = nullptr;
    USkyLightComponent* sky = nullptr;
    UExponentialHeightFogComponent* fog = nullptr;
    UStaticMeshComponent* dome = nullptr;
    Mat* clouds = nullptr;
    Mat* shaders[64] = {};
    struct Block45
    {
        float x,y,reach;
        int32 mat,n,indices;
        int64 offset;
        float lo[3],extent[3];
    };
    struct Cluster45
    {
        Pt center;
        int materialIndex=0,verts=0,indices=0;
        float range=0;
        TArray<int> pages;
        Mesh* live=nullptr;
        bool wanted=false;
    };
    struct Ready45 { int id; FProcMeshSection mesh; };
    TArray<Block45> blocks;
    TArray<Cluster45> clusters;
    TArray<TUniquePtr<FArchive>> reliefArchives;
    TFuture<TArray<Ready45>> reliefJob;
    TArray<int> reliefQueue,activeClusters;
    Pt previousPlace{1e6,1e6};
    bool landmark=false,refresh45=true,settled45=false;
    int monumentView=0;
    void initRelief();
    void detailStream();
    FProcMeshSection decode45(int id);
    Mat* flags = nullptr;
    Mat* gold = nullptr;
    Mat* arrow = nullptr;
    Mat* checkers[2] = {};
    Mesh* markers = nullptr;
    Mesh* trails = nullptr;
    struct Trail
    {
        Pt p, side;
        double birth;
    };
    TArray<Trail> rubber;
    Mat* shade = nullptr;
    Mat* vapor = nullptr;
    Mat* rubberMat = nullptr;
    double smokeClock = 0;
    TArray<uint8> data;
    TUniquePtr<FArchive> campus;
    TMap<int, Tile> cells, borders;
    using Sections = TMap<int, FProcMeshSection>;
    Sections assemble(const Tile* tile);
    TFuture<Sections> loading;
    Tile* loadingTile = nullptr;
    void undergrowth();
    TArray<TArray<Part>> kits;
    TArray<float> heights;
    int nx = 0, ny = 0;
    TArray<Road> roads;
    TArray<Barrier> walls;
    TMap<int, TArray<int>> grid;
    TArray<Stage> races;
    TArray<Pt> route;
    Vehicle cars[3];
    RunState s, lastSafe;
    TArray<RunState> history;
    int car = 0, paint = 0, wrap = 0, choice = 0, menu = 0, view = 0, weather = 0, station = 1, trans = 0, lap = 0;
    double weatherClock = 53, wet = 0, cloud = 0, clock = 0, orbit = .72, tilt = .21, zoom = 6.65, camYaw = .02,
           look = 0, throttle = 0, brake = 0, turn = 0;
    double timer = 0, start = 0, cooldown = 0, flash = 0, rewTimer = 0, chainTime = 0, notify = 0, hit = 0, autoNav = 0;
    double best[12] = {}, trap = 0, slideBest = 0, shake = 0, driftZone = 0;
    int xp = 0, medals = 0, credits = 0, upgrades = 0, gearlock = 0, weatherLock = 0, rank = 0;
    bool racing = false, hand = false, nos = false, rewinding = false, clutch = false, won = false, muted = false,
         guide = true, pad = false, hide = false;
    FString message;
    Screen screen = Showroom;
    bool mobile = false, economy = false;
    struct Packet { int id; Pt pos; ETouchType::Type phase; };
    TArray<Packet> taps;
    Pt touchOrigin = Pt::ZeroVector, touchGain{1,1}, bias = Pt::ZeroVector;
    FString touchProfile;
    bool tracing = false;
    int calibrate = -1;
    Pt tapMarks[4];
    double feedback = 0;
    Pt feedbackPos = Pt::ZeroVector;
    int steeringFinger = -1;
    double wheelAngle = 0;
    static constexpr double lockAngle = 105. / Deg;
    struct Area
    {
        Pt center;
        double x, y;
        bool hit(Pt q) const {return abs(q.X-center.X)<=x && abs(q.Y-center.Y)<=y;}
        bool round(Pt q, double padding=0) const {return (q-center).SizeSquared() <= (x+padding)*(x+padding);}
    };
    enum Pad {Wheel, Gas, Brake, Boost, Special, Drift, Pause, View, Reset, Shoot, Horn, Rewind, Up, Down, Clutch, Mini, Race};
    Area padBox(Pad id) const;
    Pt target(int i) const;
    Pt hudPoint(Pt pos) const {return (pos * touchGain + bias - touchOrigin - Pt(ox,oy)) / scale;}
    void resetFingers();
    void layoutTouch(Pt corner, double w, double h);
    void calibrateAt(Pt pos);
    struct Contact
    {
        bool held = false;
        bool ring = false, validAngle = false;
        double angle = 0;
        Screen origin = Showroom;
        Pt first = Pt::ZeroVector, last = Pt::ZeroVector;
    } touches[10];
    struct Controls
    {
        bool tap = false, gas = false, slow = false, drift = false, boost = false, rewind = false, clutch = false;
        bool hitFlight = false, map = false, pause = false, snap = false, camera = false, reset = false;
        bool up = false, down = false, race = false, music = false, mute = false, horn = false;
        Pt point = Pt::ZeroVector;
        double steer = 0, glance = 0;
    } touch;
    void readTouches();
    void finger(int id, Pt p, bool held, bool tapped);
    void touchHUD();
    void graphics(bool low);
    USoundWaveProcedural* synth = nullptr;
    TArray<uint8> tracks[2];
    int lastGear = 1;
    double shift = 0, induction = 0;
    double phase = 0, bass = 0, noise = 0, rpm = 0, whine = 0, honk = 0, ping = 0, beat = 0, whoosh = 0;
    int musicPos = 0;
    uint32 seed = 73451;
    UTexture2D* atlas = nullptr;
    UTexture2D* thumbPad = nullptr;
    UTexture2D* thumbRim = nullptr;
    struct Glyph
    {
        int x, y, width, pad;
        float advance;
    };
    TMap<int, Glyph> glyphs;
    double groundReady = 1, veil = 0;
    double scale = 1, ox = 0, oy = 0, hw = 0, hh = 0;
    FRandomStream random;
    int test = 0, frame = 0, step = 0, stamp = 0;
    double avg = 0, maxdt = 0;
    FString probe;
    FDrive(AReefHUD* h) : hud(h), pc(h->GetOwningPlayerController()), world(h->GetWorld()) {}
    ~FDrive()
    {
        if(reliefJob.IsValid())reliefJob.Wait();
        if (loading.IsValid())
            loading.Wait();
    }
    template <class T> T* keep(T* t)
    {
        hud->Assets.Add(t);
        return t;
    }
    template <class T> T* comp(USceneComponent* parent = nullptr, bool reg = true)
    {
        auto* t = NewObject<T>(set);
        t->SetMobility(EComponentMobility::Movable);
        if (parent)
            t->SetupAttachment(parent);
        if (reg)
            t->RegisterComponent();
        return t;
    }
    Mat* material(FString name)
    {
        auto* m = LoadObject<UMaterialInterface>(nullptr, *(TEXT("/Game/Art/") + name + TEXT(".") + name));
        checkf(m, TEXT("Missing %s"), *name);
        return keep(Mat::Create(m, hud));
    }
    int key(int i, int j) const { return (i + 512) * 2048 + j + 512; }
    int bucket(Pt p, double size) const { return key(FMath::FloorToInt(p.X / size), FMath::FloorToInt(p.Y / size)); }
    void init();
    void terrain();
    void stream(bool all);
    void loadCar(int id);
    void roadbook();
    void stage(FString n, FString k, double t, TArray<Pt> p);
    void inputs(double dt);
    void physics(double dt);
    void advance(double dt);
    void draw();
    void render(double dt);
    void effects();
    void trailFX();
    void audio();
    void loadFont();
    void runTests();
    void save(bool read = false);
    void select(int index);
    void garage();
    void navigate();
    void go(bool race);
    void finish();
    void reset();
    void toast(FString a, double t = 2.2)
    {
        message = a;
        notify = t;
        ping = .23;
    }
    double height(Pt p) const;
    double roadDistance(Pt p, Pt* near = nullptr) const;
    bool blocked(Pt p, double z = 0, double radius = .91) const;
    void box(double x, double y, double w, double h, Col c);
    void line(Pt a, Pt b, Col c, double t = 1);
    double label(FString text, double x, double y, double sz, Col c = Col::White, double align = 0,
                 bool italic = false);
    Pt eventIcon(int i) const;
    void map(bool big);
};
#include "Relief.inl"
#include "Landscape.inl"
#include "Touch.inl"
#include "Drive.inl"
#include "Screen.inl"

AReefMode::AReefMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = AReefController::StaticClass();
    HUDClass = AReefHUD::StaticClass();
}
bool AReefController::InputTouch(const FTouchId id, const ETouchType::Type phase, const FVector2D& location,
                                const float force, const uint64 timestamp)
{
    if (auto* h = Cast<AReefHUD>(GetHUD()); h && h->Run && h->Run->mobile && !h->Run->test)
    {
        auto& r=*h->Run;
        if (int(id.GetIndex()) < 10 && int(id.GetIndex()) >= 0 && !(r.groundReady<1 && r.veil>0))
            r.taps.Add(FDrive::Packet{int(id.GetIndex()),location,phase});
        return true;
    }
    return Super::InputTouch(id,phase,location,force,timestamp);
}
void AReefController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    if (auto* h = Cast<AReefHUD>(GetHUD()); h && h->Run)
        h->Run->resetFingers();
}
void AReefHUD::BeginPlay()
{
    Super::BeginPlay();
    Run = new FDrive(this);
    Run->init();
    SetActorTickEnabled(true);
}
void AReefHUD::Tick(float Delta)
{
    Super::Tick(Delta);
    if (Run)
        Run->advance(Delta);
}
void AReefHUD::DrawHUD()
{
    Super::DrawHUD();
    if (Run && Canvas)
    {
        Run->draw();
        if(Run->mobile && Run->feedback>0 && Run->calibrate<0 && Run->steeringFinger<0)
        {
            double r=24-Run->feedback*60;
            DrawTexture(Run->thumbRim,Run->ox+(Run->feedbackPos.X-r)*Run->scale,
                Run->oy+(Run->feedbackPos.Y-r)*Run->scale,2*r*Run->scale,2*r*Run->scale,0,0,1,1,
                Tone::fade(Tone::paper,Run->feedback*5));
        }
    }
}
void AReefHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Run)
    {
        if (!Run->test)
            Run->save();
        delete Run;
        Run = nullptr;
    }
    Super::EndPlay(Reason);
}
