static void AppendPatch(FProcMeshSection& section, const Part& p, const FTransform* x = nullptr)
{
    auto& buf = section.ProcVertexBuffer;
    int base = buf.AddUninitialized(p.n);
    for (int i = 0; i < p.n; i++)
    {
        const auto& a = p.v[i];
        V3 pos(a.x, a.y, a.z), n(a.nx, a.ny, a.nz);
        if (x)
        {
            pos = x->TransformPosition(pos);
            n = x->TransformVectorNoScale(n);
        }
        auto& b = *new (&buf[base + i]) FProcMeshVertex;
        b.Position = pos;
        b.Normal = n;
        b.UV0 = {a.u, a.v};
        b.UV1 = {a.metal * .01, a.rough / 255.};
        b.Color = FColor(a.r, a.g, a.b, a.a);
        b.Tangent = FProcMeshTangent((n ^ V3(0, abs(n.Z) > .8 ? 1 : 0, abs(n.Z) > .8 ? 0 : 1)).GetSafeNormal(), false);
        section.SectionLocalBox += pos;
    }
    int count = p.ni ? p.ni : p.n;
    int first = section.ProcIndexBuffer.AddUninitialized(count);
    for (int i = 0; i < count; i++)
        section.ProcIndexBuffer[first + i] = base + (p.ni ? p.idx[i] : i);
}
void FDrive::terrain()
{
    auto cell = [&](int i, int j) -> Tile& {
        Tile& c = cells.FindOrAdd(key(i, j));
        c.center = Pt(i * 80 + 40, j * 80 + 40);
        return c;
    };
    Reader r{nullptr};
    const FString dir = FPaths::ProjectContentDir() / TEXT("Pocket");
    if (mobile && IFileManager::Get().FileExists(*(dir / TEXT("World.idx"))))
    {
        // Read one contiguous block per visible 80 m cell, keeping only the
        // instanced object templates in memory between uploads.
        TArray<uint8> table;
        FFileHelper::LoadFileToArray(table, *(dir / TEXT("World.idx")));
        r.p = table.GetData();
        for (int count = r.i(); count > 0; count--)
        {
            int i = r.i(), j = r.i(), mat = r.i(), nv = r.i(), ni = r.i(), off = r.i();
            cell(i, j).geo.Emplace(mat, nv, ni, off);
        }
        int begin = r.i();
        campus.Reset(IFileManager::Get().CreateFileReader(*(dir / TEXT("South.bin"))));
        check(campus && campus->TotalSize() > begin);
        data.SetNumUninitialized(int(campus->TotalSize() - begin));
        campus->Seek(begin);
        campus->Serialize(data.GetData(), data.Num());
        r.p = data.GetData();
        UE_LOG(LogTemp, Display, TEXT("Campus streaming enabled. Resident bytes %d"), data.Num());
    }
    else
    {
        data = Bytes(TEXT("South.bin"));
        r.p = data.GetData();
        for (int count = r.i(); count > 0; count--)
        {
            int i = r.i(), j = r.i();
            cell(i, j).geo.Emplace(r);
        }
    }
    int total = r.i();
    for (int i = 0; i < total; i++)
    {
        int type = r.i(), count = r.i(), n = r.i();
        for (int j = 0; j < count; j++)
        {
            Pt loc = r.pt();
            double z = r.f(), y = r.f(), sx = r.f(), sy = r.f(), sz = r.f();
            Tile& t = type == 18 ? borders.FindOrAdd(bucket(loc, 24))
                                 : cell(FMath::FloorToInt(loc.X / 80), FMath::FloorToInt(loc.Y / 80));
            if (type == 18)
                t.center = Pt(floor(loc.X / 24) * 24 + 12, floor(loc.Y / 24) * 24 + 12);
            t.plants.Add(Placement{i, FTransform(FRotator(0, -y * Deg, 0), W(loc, z), V3(sy, sx, sz))});
        }
        auto& model = kits.AddDefaulted_GetRef();
        for (int j = 0; j < n; j++)
            model.Emplace(r);
        (void)type;
    }
    check(r.p == data.GetData() + data.Num());
    auto track = Bytes(TEXT("Track.bin"));
    r.p = track.GetData();
    nx = r.i();
    ny = r.i();
    heights.Append((const float*)r.p, nx * ny);
    r.p += nx * ny * 4;
    for (int j = r.i(); j > 0; j--)
    {
        int count = r.i();
        double w = r.f();
        Pt a = r.pt();
        for (int i = 1; i < count; i++)
        {
            Pt b = r.pt();
            roads.Add({a, b, w});
            a = b;
        }
    }
    auto barrier = [&](Pt a, Pt b, double radius, double h) {
        int id = walls.Add({a, b, radius, h});
        for (int x = FMath::FloorToInt((FMath::Min(a.X, b.X) - 4) / 20);
             x <= FMath::FloorToInt((FMath::Max(a.X, b.X) + 4) / 20); x++)
            for (int y = FMath::FloorToInt((FMath::Min(a.Y, b.Y) - 4) / 20);
                 y <= FMath::FloorToInt((FMath::Max(a.Y, b.Y) + 4) / 20); y++)
                grid.FindOrAdd(key(x, y)).Add(id);
    };
    for (int i = r.i(); i > 0; i--)
    {
        Pt p = r.pt();
        double rr = r.f();
        barrier(p, p, rr, rr > .5 ? 3. : 6.);
    }
    for (int i = r.i(); i > 0; i--)
    {
        Pt a = r.pt(), b = r.pt();
        double h = r.f();
        barrier(a, b, .15, h);
    }
    check(r.p == track.GetData() + track.Num());
    UE_LOG(LogTemp, Display, TEXT("SOUTH loaded %d tiles, %d roads, %d contacts"), cells.Num(), roads.Num(),
           walls.Num());
}
double FDrive::height(Pt p) const
{
    double x = FMath::Clamp(p.X + 1260, 0., nx - 1.001), y = FMath::Clamp(p.Y + 800, 0., ny - 1.001);
    int i = int(y) * nx + int(x);
    double z = Mix(Mix(heights[i], heights[i + 1], x - int(x)), Mix(heights[i + nx], heights[i + nx + 1], x - int(x)),
                   y - int(y));
    double lateral = p.Y < -65 ? abs(p.X - (-2 + (p.Y + 65) * .022)) - 4.3
                               : FMath::Min(abs(p.X + 21 - .0015 * p.Y), abs(p.X - 23.48 - .0073 * p.Y)) - 2.3;
    if (p.Y >= -65 && p.Y < -22)
        lateral = FMath::Min(abs(p.X + 2 + .45 * (p.Y + 65)), abs(p.X + 2 - .59 * (p.Y + 65))) - 2.1;
    double lift = .077 * Sat(1 - lateral / 3.75) * Sat((p.Y + 503) / 8) * Sat((675 - p.Y) / 31);
    return z + lift + .013;
}
bool FDrive::blocked(Pt p, double z, double radius) const
{
    if (p.X < -918 || p.X > 753 || p.Y < -516 || p.Y > 870)
        return true;
    if (z < .4 && ((p - Pt(-458, -318)).Size() < 44 || (p - Pt(1, 490)).Size() < 9.3))
        return true;
    if (auto* list = grid.Find(bucket(p, 20)))
        for (int i : *list)
        {
            auto& b = walls[i];
            if (z < b.h && (Closest(p, b.a, b.b) - p).SizeSquared() < FMath::Square(b.radius + radius))
                return true;
        }
    return false;
}
double FDrive::roadDistance(Pt p, Pt* near) const
{
    double bestDist = 1.e9;
    for (auto& r : roads)
    {
        Pt q = Closest(p, r.a, r.b);
        double d = (q - p).Size() - r.width * .5;
        if (d < bestDist)
        {
            bestDist = d;
            if (near)
                *near = q;
        }
    }
    return bestDist;
}
void FDrive::stream(bool all)
{
    double nearest = 1e12;
    Tile* pending = nullptr;
    for (auto& it : cells)
    {
        Tile& tile = it.Value;
        double d = (tile.center - s.pos).SizeSquared();
        if (tile.live)
        {
            if (d > (mobile ? (economy ? 166 * 166 : 194 * 194) : 290 * 290))
            {
                tile.live->DestroyComponent();
                if (mobile)
                    tile.live->ClearAllMeshSections();
                tile.live = nullptr;
            }
        }
        else if (d < (mobile ? (economy ? 134 * 134 : 163 * 163) : 220 * 220) && d < nearest)
        {
            pending = &tile;
            nearest = d;
        }
    }
    // Restrict transfers to one tile per frame. During fast travel wait for a
    // ring of nearby terrain before starting the countdown or accepting throttle.
    groundReady = pending ? Sat(sqrt(nearest) / 132.) : 1.;
    if (all)
        veil = groundReady < 1 ? 1. : 0.;
    Sections parts;
    if (campus)
    {
        // Only one worker accesses the archive. Tile geometry and templates
        // are immutable after terrain(). UObject changes stay on this thread.
        if (!loading.IsValid())
        {
            if (pending)
            {
                loadingTile = pending;
                loading = Async(EAsyncExecution::ThreadPool, [this, pending]() { return assemble(pending); });
            }
            return;
        }
        if (!loading.IsReady())
            return;
        parts = loading.Get();
        loading = TFuture<Sections>();
        pending = loadingTile;
        loadingTile = nullptr;
        if ((pending->center - s.pos).SizeSquared() > 194 * 194)
            return;
    }
    else if (pending)
        parts = assemble(pending);
    else
        return;
    auto* c = comp<Mesh>(anchor, false);
    c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    c->SetCastShadow(true);
    c->bCastDynamicShadow = true;
    int i = 0;
    for (auto& it : parts)
    {
        c->SetProcMeshSection(i, it.Value);
        c->SetMaterial(i, shaders[it.Key]);
        i++;
    }
    c->RegisterComponent();
    pending->live = c;
}
FDrive::Sections FDrive::assemble(const Tile* pending)
{
    Sections parts;
    TMap<int, FIntPoint> sizes;
    auto account = [&](const Part& patch) {
        auto& size = sizes.FindOrAdd(patch.mat, FIntPoint(0, 0));
        size.X += patch.n;
        size.Y += patch.ni ? patch.ni : patch.n;
    };
    for (const auto& patch : pending->geo)
        account(patch);
    for (const auto& placement : pending->plants)
        for (const auto& patch : kits[placement.model])
            account(patch);
    for (auto& pair : sizes)
    {
        auto& out = parts.FindOrAdd(pair.Key);
        out.ProcVertexBuffer.Reserve(pair.Value.X);
        out.ProcIndexBuffer.Reserve(pair.Value.Y);
    }
    if (campus && !pending->geo.IsEmpty())
    {
        int begin = pending->geo[0].offset;
        const Part& end = pending->geo.Last();
        int size = end.offset - begin + end.n * int(sizeof(Vertex)) + end.ni * 4;
        TArray<uint8> scratch;
        scratch.SetNumUninitialized(size);
        campus->Seek(begin);
        campus->Serialize(scratch.GetData(), size);
        for (Part patch : pending->geo)
        {
            patch.v = reinterpret_cast<const Vertex*>(scratch.GetData() + (patch.offset - begin));
            patch.idx = reinterpret_cast<const uint32*>(patch.v + patch.n);
            AppendPatch(parts.FindOrAdd(patch.mat), patch);
        }
    }
    else
        for (auto& p : pending->geo)
            AppendPatch(parts.FindOrAdd(p.mat), p);
    for (auto& a : pending->plants)
        for (auto& p : kits[a.model])
            AppendPatch(parts.FindOrAdd(p.mat), p, &a.transform);
    return parts;
}
// Near-field detail has a separate 24 m grid. Fade the cost by limiting each frame to one upload.
void FDrive::undergrowth()
{
    Tile* next = nullptr;
    double nearest = mobile ? (economy ? 0. : 30. * 30.) : 48. * 48.;
    for (auto& item : borders)
    {
        auto& tile = item.Value;
        double d = (tile.center - s.pos).SizeSquared();
        if (tile.live)
        {
            if ((mobile && economy) || d > (mobile ? 42. * 42. : 66. * 66.))
            {
                tile.live->DestroyComponent();
                if (mobile)
                    tile.live->ClearAllMeshSections();
                tile.live = nullptr;
            }
        }
        else if (d < nearest)
        {
            nearest = d;
            next = &tile;
        }
    }
    if (!next)
        return;
    TMap<int, FProcMeshSection> batches;
    for (auto& plant : next->plants)
        for (auto& patch : kits[plant.model])
            AppendPatch(batches.FindOrAdd(patch.mat), patch, &plant.transform);
    auto* display = comp<Mesh>(anchor, false);
    display->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    display->SetCastShadow(!mobile);
    int index = 0;
    for (auto& batch : batches)
    {
        display->SetProcMeshSection(index, batch.Value);
        display->SetMaterial(index++, shaders[batch.Key]);
    }
    display->RegisterComponent();
    next->live = display;
}
void FDrive::loadCar(int id)
{
    auto& v = cars[id];
    if (v.root)
        return;
    TArray<uint8> bytes;
    auto name = FString::Printf(TEXT("Car%d.bin"), id);
    if (!campus || !FFileHelper::LoadFileToArray(bytes, *(FPaths::ProjectContentDir() / TEXT("Pocket") / name)))
        bytes = Bytes(name);
    Reader r{bytes.GetData()};
    v.root = comp<USceneComponent>(anchor);
    v.paint = material(TEXT("Coach"));
    v.glass = material(TEXT("Glazing"));
    v.tail = material(TEXT("Coach"));
    v.tail->SetScalarParameterValue(TEXT("Glow"), 2);
    Mat* lamps = material(TEXT("Coach"));
    lamps->SetScalarParameterValue(TEXT("Glow"), 2.5);
    Mat* mats[] = {v.paint, v.glass, v.tail, lamps, nullptr, nullptr, nullptr, nullptr, nullptr};
    if (id == 1)
        for (int j = 0; j < 5; j++)
        {
            Mat* panel = material(TEXT("Coach"));
            panel->SetTextureParameterValue(
                TEXT("RaceArt"),
                LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/Race%d.Race%d"), j, j)));
            mats[4 + j] = v.factory[j] = panel;
        }
    for (int count = r.i(); count; count--)
    {
        int wheel = r.i();
        float x = r.f(), y = r.f(), z = r.f();
        Part p(r);
        auto* c = comp<Mesh>(v.root, false);
        c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        c->SetCastShadow(true);
        c->bCastDynamicShadow = true;
        c->SetRelativeLocation({x, y, z});
        if (wheel)
            v.wheels[wheel - 1] = c;
        FProcMeshSection section;
        AppendPatch(section, p);
        if (p.mat >= 4)
            for (auto& point : section.ProcVertexBuffer)
            {
                point.UV2 = point.UV0;
                point.UV0 = Pt(point.Position.X * .01, point.Position.Y * .01);
            }
        c->SetProcMeshSection(0, section);
        c->SetMaterial(0, mats[p.mat]);
        c->SetCastShadow(p.mat != 1);
        c->RegisterComponent();
    }
    check(r.p == bytes.GetData() + bytes.Num());
    if (id == 2)
    {
        v.paint->SetVectorParameterValue(TEXT("Tint"), Col(.015f, .19f, .94f));
        v.paint->SetScalarParameterValue(TEXT("Wrap"), 1);
        v.root->SetVisibility(false, true);
    }
}
static const Col Paints[] = {Col(.88f, .035f, .009f), Col(.78f, .85f, .9f),  Col(.025f, .14f, .78f),
                             Col(.005f, .405f, .32f), Col(.92f, .48f, .01f), Col(.03f, .035f, .06f),
                             Col(.59f, .04f, .35f)};
void FDrive::select(int index)
{
    int previous = car;
    car = (index + 2) % 2;
    if (previous != car && car == 1)
        wrap = 3;
    if (car == 0 && wrap == 3)
        wrap = 0;
    loadCar(car);
    for (int i = 0; i < 2; i++)
        if (cars[i].root)
            cars[i].root->SetVisibility(i == car, true);
    cars[car].paint->SetVectorParameterValue(TEXT("Tint"), Paints[paint]);
    cars[car].paint->SetScalarParameterValue(TEXT("Wrap"), wrap);
    if (car == 1)
        for (Mat* panel : cars[car].factory)
        {
            panel->SetVectorParameterValue(TEXT("Tint"), Paints[paint]);
            panel->SetScalarParameterValue(TEXT("Wrap"), wrap);
        }
}
void FDrive::init()
{
    random.Initialize(FPlatformTime::Cycles());
    FParse::Value(FCommandLine::Get(), TEXT("SouthTest="), test);
    mobile = PLATFORM_ANDROID || test == 6 || FParse::Param(FCommandLine::Get(), TEXT("SouthTouch"));
    if (test)
    {
        random.Initialize(77);
        GEngine->bEnableOnScreenDebugMessages = false;
    }
    else
        save(true);
    set = world->SpawnActor<AActor>();
    anchor = comp<USceneComponent>();
    set->SetRootComponent(anchor);
    cam = world->SpawnActor<ACameraActor>();
    cam->GetCameraComponent()->bConstrainAspectRatio = false;
    pc->bAutoManageActiveCameraTarget = false;
    pc->SetViewTarget(cam);
    if (mobile)
    {
        pc->SetInputMode(FInputModeGameOnly());
        pc->bShowMouseCursor = false;
        pc->ActivateTouchInterface(nullptr);
        pc->bEnableTouchEvents = true;
    }
    else if (!test && !FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen")))
    {
        pc->bShowMouseCursor = true;
        pc->SetInputMode(FInputModeGameAndUI()
                             .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
                             .SetHideCursorDuringCapture(false));
    }
    sun = comp<UDirectionalLightComponent>(anchor, false);
    sun->SetCastShadows(true);
    sun->CastDynamicShadows = true;
    sun->ContactShadowLength = .09f;
    sun->SetShadowAmount(1.f);
    sun->RegisterComponent();
    sun->SetWorldRotation(FRotator(-38, -133, 0));
    sun->SetLightColor(Col(1, .86f, .67f));
    sun->SetIntensity(6.2f);
    sun->SetDynamicShadowDistanceMovableLight(11500);
    sun->SetDynamicShadowCascades(3);
    if (mobile)
    {
        bool low = false;
        if (!test)
            GConfig->GetBool(TEXT("South"), TEXT("Economy"), low, GGameUserSettingsIni);
        graphics(low);
    }
    sun->SetLightSourceAngle(1.8f);
    sky = comp<USkyLightComponent>(anchor, false);
    sky->SourceType = SLS_SpecifiedCubemap;
    sky->SetCubemap(LoadObject<UTextureCube>(nullptr, TEXT("/Game/Art/Clouds.Clouds")));
    sky->SetIntensity(.57f);
    sky->SetLowerHemisphereColor(Col(.12f, .125, .135f));
    sky->RegisterComponent();
    fog = comp<UExponentialHeightFogComponent>(anchor);
    fog->SetFogDensity(.018f);
    fog->SetStartDistance(1200);
    fog->SetFogHeightFalloff(.09f);
    clouds = material(TEXT("Firmament"));
    dome = comp<UStaticMeshComponent>(anchor, false);
    dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    dome->SetCastShadow(false);
    dome->SetRelativeScale3D(V3(8500));
    dome->SetMaterial(0, clouds);
    dome->RegisterComponent();
    for (int i = 0; i < 57; i++)
    {
        if (i == 56)
        {
            shaders[i] = material(TEXT("Lawn"));
            continue;
        }
        shaders[i] = material(i == 0                                       ? TEXT("Village")
                              : (i >= 16 && i <= 24) || i == 26 || i == 27 ? TEXT("Leaf")
                              : i <= 3 || i == 37                          ? TEXT("Paving")
                                                                           : TEXT("Brick"));
        if (i)
            shaders[i]->SetTextureParameterValue(
                TEXT("Albedo"), LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/T%02d.T%02d"),
                                                                                 i == 37 ? 1 : i, i == 37 ? 1 : i)));
        if (i == 12 || i == 14)
        {
            shaders[i]->SetScalarParameterValue(TEXT("Window"), 1.f);
            shaders[i]->SetScalarParameterValue(TEXT("Rough"), .21f);
        }
        if (i == 4)
            shaders[i]->SetScalarParameterValue(TEXT("Meadow"), 1.f);
        if (i == 1 || i == 2 || i == 3 || i == 4 || (i >= 6 && i <= 11) || i == 15 || i == 25 || (i >= 28 && i <= 30))
        {
            shaders[i]->SetTextureParameterValue(
                TEXT("Bump"), LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/N%02d.N%02d"), i, i)));
            shaders[i]->SetScalarParameterValue(TEXT("Relief"), i <= 3 ? .73f : i == 4 ? .42f : .67f);
        }
    }
    shaders[37]->SetScalarParameterValue(TEXT("Wet"), 1.);
    initRelief();
    markers = comp<Mesh>(anchor);
    markers->SetCastShadow(false);
    trails = comp<Mesh>(anchor);
    trails->SetCastShadow(false);
    for (int i = 0; i < 2; i++)
    {
        checkers[i] = material(TEXT("Signal"));
        checkers[i]->SetVectorParameterValue(TEXT("Tint"), i ? Col(1.3f, 1.3f, 1.3f) : Col(.004f, .008f, .015f));
    }
    flags = material(TEXT("Signal"));
    flags->SetVectorParameterValue(TEXT("Tint"), Col(.01f, 1.8f, 2.5));
    gold = material(TEXT("Signal"));
    gold->SetVectorParameterValue(TEXT("Tint"), Col(2.6f, 1.4f, .04f));
    arrow = material(TEXT("Mist"));
    arrow->SetVectorParameterValue(TEXT("Tint"), Col(.01f, 2., 1.8f));
    arrow->SetScalarParameterValue(TEXT("Opacity"), .72f);
    auto tint = [&](Col c, float alpha) {
        auto* m = material(TEXT("Mist"));
        m->SetVectorParameterValue(TEXT("Tint"), c);
        m->SetScalarParameterValue(TEXT("Opacity"), alpha);
        return m;
    };
    shade = tint(Col(.001f, .001f, .003f), .146f);
    rubberMat = tint(Col(.011f, .01f, .014f), .41f);
    vapor = tint(Col(.64f, .69f, .78f), .058f);
    trails->SetMaterial(0, shade);
    trails->SetMaterial(1, rubberMat);
    trails->SetMaterial(2, vapor);
    terrain();
    roadbook();
    loadFont();
    select(car);
    loadCar(2);
    garage();
    synth = keep(NewObject<USoundWaveProcedural>(hud));
    synth->NumChannels = 1;
    synth->SetSampleRate(32000);
    synth->Duration = INDEFINITELY_LOOPING_DURATION;
    synth->bLooping = false;
    tracks[0] = Bytes(TEXT("Song1.pcm"));
    tracks[1] = Bytes(TEXT("Song2.pcm"));
    audio();
    UGameplayStatics::SpawnSound2D(world, synth, .82f);
    render(.016);
    UE_LOG(LogTemp, Display, TEXT("SOUTH READY"));
}
