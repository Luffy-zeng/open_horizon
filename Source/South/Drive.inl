void FDrive::stage(FString title, FString style, double t, TArray<Pt> p)
{
    Stage a{title, style, p, t, {}, 0, {}};
    a.lengths.Add(0);
    for (int i = 1; i < p.Num(); i++)
    {
        a.length += (p[i] - p[i - 1]).Size();
        a.lengths.Add(a.length);
    }
    // Plan a speed envelope at one-metre intervals. Forward acceleration and
    // backward braking passes keep the non-contact target car on time in corners.
    int n = FMath::CeilToInt(a.length);
    TArray<double> v;
    v.Init(47., n + 1);
    v[0] = 0;
    for (int i = 1; i + 1 < p.Num(); ++i)
    {
        double angle = abs(Turn(Angle(p[i + 1] - p[i]) - Angle(p[i] - p[i - 1])));
        int k = FMath::RoundToInt(a.lengths[i]);
        v[k] = FMath::Clamp(8. / FMath::Max(.1, angle) + 3., 8., 47.);
    }
    for (int i = 1; i <= n; i++)
        v[i] = FMath::Min(v[i], sqrt(v[i - 1] * v[i - 1] + 19. / (1. + v[i - 1] * .021)));
    for (int i = n - 1; i > 0; i--)
        v[i] = FMath::Min(v[i], sqrt(v[i + 1] * v[i + 1] + 23.));
    a.pacer.Add(0.);
    for (int i = 1; i <= n; ++i)
    {
        double delta = 2. * FMath::Min(1., a.length - i + 1) / (v[i] + v[i - 1]);
        a.pacer.Add(a.pacer.Last() + delta);
    }
    double factor = t / a.pacer.Last();
    for (auto& time : a.pacer)
        time *= factor;
    races.Add(MoveTemp(a));
}
void FDrive::roadbook()
{
    stage(TEXT("南门破晓"), TEXT("直线加速"), 12.5, {{-10, -432}, {-8, -356}, {-6, -274}, {-4, -184}, {-2, -85}});
    stage(TEXT("榕荫穿梭"), TEXT("公路冲刺"), 29,
          {{24, 55}, {24.7, 168}, {25.4, 271}, {26.1, 371}, {26.9, 486}, {27.55, 576}, {28.4, 693}});
    TArray<Pt> loop = {{38, 33},   {90, 34},   {158, 50},  {220, 72},  {302, 85},  {417, 84},  {513, 85},
                       {575, 87},  {552, 182}, {533, 244}, {478, 229}, {403, 208}, {300, 179}, {266, 171},
                       {160, 171}, {95, 171},  {26, 171},  {24, 91},   {24, 39},   {38, 33}};
    loop.Append(TArray<Pt>(loop.GetData() + 1, loop.Num() - 1));
    stage(TEXT("东园双环"), TEXT("环道 · 2 圈"), 142, loop);
    stage(TEXT("珠江来风"), TEXT("街道冲刺"), 71,
          {{577, 92},
           {550, 188},
           {533, 245},
           {513, 309},
           {484, 406},
           {453, 505},
           {453, 584},
           {453, 664},
           {453, 725},
           {335, 722},
           {228, 716},
           {165, 711},
           {115, 699},
           {28.5, 699},
           {28, 641},
           {27, 520}});
    stage(TEXT("西园折返"), TEXT("混合路面"), 57,
          {{-46, 4},
           {-114, 4},
           {-215, 4},
           {-286, 5},
           {-368, 0},
           {-415, -7},
           {-389, -56},
           {-345, -151},
           {-308, -187},
           {-276, -207},
           {-197, -168},
           {-116, -128},
           {-115, -24},
           {-23, -22}});
    stage(TEXT("红楼掠影"), TEXT("计时挑战"), 55,
          {{-28, 171},
           {-95, 171},
           {-160, 172},
           {-239, 172},
           {-270, 172},
           {-280, 160},
           {-316, 159},
           {-390, 159},
           {-420, 80},
           {-427, 39},
           {-416, -7},
           {-369, 0},
           {-287, 5},
           {-215, 4},
           {-116, 4},
           {-23, 4}});
    stage(TEXT("日落长弯"), TEXT("公路冲刺"), 64,
          {{-506, -391},
           {-359, -339},
           {-279, -291},
           {-198, -292},
           {-118, -293},
           {-9, -294},
           {-5, -237},
           {-2, -130},
           {105, -131},
           {219, -94},
           {253, -70},
           {309, -62},
           {447, -54},
           {529, -43},
           {551, -30},
           {580, 7}});
    stage(TEXT("逆风北上"), TEXT("终章 · 耐力"), 105,
          {{-9, -403}, {-7, -292}, {-5, -240}, {-2, -130}, {105, -131}, {219, -94}, {237, -79}, {254, -51}, {243, -11},
           {221, 71},  {306, 85},  {417, 84},  {515, 85},  {575, 87},   {552, 182}, {533, 244}, {514, 309}, {484, 406},
           {453, 505}, {453, 586}, {453, 664}, {453, 726}, {335, 722},  {227, 715}, {165, 711}, {115, 699}, {28.5, 699},
           {28, 642},  {28, 582},  {27, 491},  {26, 412},  {25, 318},   {25, 229},  {25, 171},  {24, 45}});
    for (int j = 0; j < races.Num(); j++)
    {
        auto& a = races[j];
        int conflicts = 0;
        for (double d = 0; d < a.length; d += .5)
            if (blocked(a.at(d)))
                conflicts++;
        UE_LOG(LogTemp, Display, TEXT("SOUTH route %d %.0fm obstructed samples=%d"), j, a.length, conflicts);
    }
}
void FDrive::save(bool read)
{
    if (test && test != 4)
        return;
    FString path = FPaths::ProjectSavedDir() / (test ? TEXT("SouthTest04.tmp") : TEXT("South01.sav"));
    int* settings[] = {&car, &paint, &wrap, &station, &trans, &credits, &xp, &medals, &upgrades};
    if (read)
    {
        TArray<uint8> b;
        if (!FFileHelper::LoadFileToArray(b, *path) ||
            b.Num() != sizeof(settings) / sizeof(int*) * 4 + sizeof(best) + 16)
            return;
        Reader r{b.GetData()};
        for (auto* i : settings)
            *i = r.i();
        for (double& v : best)
            v = r.get<double>();
        trap = r.get<double>();
        slideBest = r.get<double>();
        car = FMath::Clamp(car, 0, 1);
        paint = FMath::Clamp(paint, 0, 6);
        wrap = FMath::Clamp(wrap, 0, car ? 3 : 2);
        upgrades = FMath::Clamp(upgrades, 0, 3);
        station = FMath::Clamp(station, 0, 2);
        trans = FMath::Clamp(trans, 0, 2);
    }
    else
    {
        TArray<uint8> b;
        for (auto* i : settings)
            b.Append((uint8*)i, 4);
        b.Append((uint8*)best, sizeof(best));
        b.Append((uint8*)&trap, 8);
        b.Append((uint8*)&slideBest, 8);
        FFileHelper::SaveArrayToFile(b, *path);
    }
}
void FDrive::garage()
{
    screen = Showroom;
    racing = false;
    route.Empty();
    s = RunState();
    s.pos = Pt(-6.86, -298);
    s.yaw = s.course = .025;
    orbit = .64;
    tilt = .154;
    zoom = 8.25;
    timer = 0;
    notify = 0;
    rubber.Empty();
    history.Empty();
    cars[2].root->SetVisibility(false, true);
    stream(true);
}
void FDrive::go(bool race)
{
    auto& a = races[choice];
    racing = race;
    screen = Open;
    route.Empty();
    rubber.Empty();
    history.Empty();
    s = RunState();
    s.pos = a.path[0];
    s.yaw = s.course = Angle(a.path[1] - s.pos);
    lastSafe = s;
    camYaw = s.yaw;
    start = race ? 3.3 : 0;
    notify = 0;
    cooldown = 0;
    timer = 0;
    rank = 0;
    rewinding = false;
    driftZone = 0;
    hit = 0;
    look = 0;
    view = 0;
    cars[2].root->SetVisibility(race, true);
    stream(true);
    save();
    if (!test)
        pc->bShowMouseCursor = false;
}
void FDrive::reset()
{
    auto& a = races[choice];
    Pt p;
    double y = s.yaw;
    if (racing)
    {
        p = a.path[s.gate - 1];
        y = Angle(a.path[s.gate] - p);
        s.elapsed += 2;
    }
    else
    {
        roadDistance(s.pos, &p);
        if (blocked(p))
        {
            p = lastSafe.pos;
            y = lastSafe.yaw;
        }
    }
    s.pos = p;
    s.yaw = s.course = camYaw = y;
    s.steer = s.slide = 0;
    s.drifting = s.boost = s.charging = s.waitForBoostRelease = false;
    s.speed = s.flight = s.air = s.clean = s.skill = s.chain = 0;
    s.gear = 1;
    history.Empty();
    hit = .5;
    toast(TEXT("回到赛道"));
}
void FDrive::finish()
{
    racing = false;
    screen = Podium;
    won = s.elapsed <= races[choice].goal;
    bool record = best[choice] == 0 || best[choice] > s.elapsed;
    if (record)
        best[choice] = s.elapsed;
    if (won)
        medals |= 1 << choice;
    rank = won ? 1 : 2;
    credits += won ? 2500 : 950;
    xp += won ? 1000 : 400;
    save();
    ping = .86;
}
void FDrive::navigate()
{
    const Pt target = races[choice].path[0];
    // Split road centre lines at all nearby junctions, then solve a shortest path.
    TArray<Pt> nodes;
    TArray<TArray<int>> links;
    auto insert = [&](Pt p) {
        for (int j = 0; j < nodes.Num(); j++)
            if ((p - nodes[j]).Size() < 4.)
                return j;
        links.AddDefaulted();
        return nodes.Add(p);
    };
    Pt q, u;
    roadDistance(s.pos, &q);
    roadDistance(target, &u);
    int src = insert(q), dst = insert(u);
    for (auto& r : roads)
    {
        insert(r.a);
        insert(r.b);
    }
    for (auto& r : roads)
    {
        TArray<int> seg;
        for (int j = 0; j < nodes.Num(); j++)
            if ((nodes[j] - Closest(nodes[j], r.a, r.b)).Size() < 5)
                seg.Add(j);
        seg.Sort([&](int a, int b) { return (nodes[a] - r.a).SizeSquared() < (nodes[b] - r.a).SizeSquared(); });
        for (int j = 1; j < seg.Num(); j++)
        {
            links[seg[j]].Add(seg[j - 1]);
            links[seg[j - 1]].Add(seg[j]);
        }
    }
    TArray<int> prev;
    TArray<double> dist;
    TArray<bool> visited;
    prev.Init(-1, nodes.Num());
    dist.Init(1e9, nodes.Num());
    visited.Init(false, nodes.Num());
    dist[src] = 0;
    for (int i = 0; i < nodes.Num(); i++)
    {
        int j = -1;
        for (int k = 0; k < nodes.Num(); k++)
            if (!visited[k] && (j < 0 || dist[k] < dist[j]))
                j = k;
        if (j < 0 || j == dst)
            break;
        visited[j] = true;
        for (int k : links[j])
        {
            double d = dist[j] + (nodes[j] - nodes[k]).Size();
            if (d < dist[k])
            {
                dist[k] = d;
                prev[k] = j;
            }
        }
    }
    route.Empty();
    for (int j = dst; j >= 0; j = prev[j])
        route.Insert(nodes[j], 0);
    route.Add(target);
    screen = Open;
    autoNav = 2;
    toast(TEXT("导航已开启    抵达起点后按 ENTER"));
}
void FDrive::inputs(double dt)
{
    if (mobile && test != 6)
        readTouches();
    if(mobile && calibrate>=0)return;
    auto down = [&](FKey k) {
        if (mobile && ((k == EKeys::W && (touch.gas || touch.boost)) || (k == EKeys::S && touch.slow) ||
                       (k == EKeys::R && touch.rewind) || (k == EKeys::N && touch.boost) ||
                       (k == EKeys::SpaceBar && touch.drift) || (k == EKeys::LeftShift && touch.clutch)))
            return true;
        return (!test || test == 2 || test == 4) && pc->IsInputKeyDown(k);
    };
    auto press = [&](FKey k) {
        if (mobile && ((k == EKeys::Escape && (touch.pause || pc->WasInputKeyJustPressed(EKeys::Android_Back))) ||
                       (k == EKeys::M && touch.map) || (k == EKeys::P && touch.snap) ||
                       (k == EKeys::Enter && touch.race) || (k == EKeys::Tab && touch.camera) ||
                       (k == EKeys::F && touch.hitFlight) || (k == EKeys::T && touch.reset) ||
                       (k == EKeys::E && touch.up) || (k == EKeys::Q && touch.down) ||
                       (k == EKeys::Equals && touch.music) || (k == EKeys::F8 && touch.mute) ||
                       (k == EKeys::H && touch.horn)))
            return true;
        return (!test || test == 2 || test == 4) && pc->WasInputKeyJustPressed(k);
    };
    auto axis = [&](FKey k) -> double { return test && test != 2 && test != 4 ? 0. : pc->GetInputAnalogKeyState(k); };
    bool a = press(EKeys::Gamepad_FaceButton_Bottom),
         back = press(EKeys::Escape) || press(EKeys::Gamepad_Special_Right), b = press(EKeys::Gamepad_FaceButton_Right);
    bool left = press(EKeys::Left) || press(EKeys::A) || press(EKeys::Gamepad_DPad_Left);
    bool right = press(EKeys::Right) || press(EKeys::D) || press(EKeys::Gamepad_DPad_Right);
    bool up = press(EKeys::Up) || press(EKeys::W) || press(EKeys::Gamepad_DPad_Up);
    bool dn = press(EKeys::Down) || press(EKeys::S) || press(EKeys::Gamepad_DPad_Down);
    bool enter = press(EKeys::Enter) || a;
    if (a || b || abs(axis(EKeys::Gamepad_LeftX)) > .3 || axis(EKeys::Gamepad_RightTriggerAxis) > .15)
        pad = true;
    if (press(EKeys::W) || press(EKeys::Enter) || press(EKeys::A))
        pad = false;
    bool context = press(EKeys::Gamepad_Special_Left);
    bool m = press(EKeys::M) || context;
    bool photo = press(EKeys::P) || (screen == Open && press(EKeys::Gamepad_DPad_Up));
    if (press(EKeys::Equals) || press(EKeys::Hyphen) || (screen == Open && press(EKeys::Gamepad_DPad_Right)))
    {
        station = (station + (press(EKeys::Hyphen) ? 2 : 1)) % 3;
        musicPos = 0;
        toast(station == 0   ? TEXT("电台关闭")
              : station == 1 ? TEXT("01    RACING GAME MENU")
                             : TEXT("02    DARKNESS ROAD"));
    }
    if (press(EKeys::F8))
        muted = !muted;
    if (!test && !mobile)
        pc->bShowMouseCursor = screen == Showroom || screen == Atlas || screen == Break || screen == Podium;
    float mx = 0, my = 0;
    bool click = press(EKeys::LeftMouseButton) && pc->GetMousePosition(mx, my);
    double ux = (mx - ox) / scale, uy = (my - oy) / scale;
    if (mobile)
    {
        click = touch.tap;
        ux = touch.point.X;
        uy = touch.point.Y;
    }
    if (screen == Showroom)
    {
        if(mobile && click && ux>=1092 && ux<=1368 && uy>=622 && uy<=686)
        {
            screen=Photo;landmark=true;refresh45=true;settled45=false;monumentView=0;
            orbit=0;tilt=0;zoom=19.645;s.pos=Pt(1,169.645);
            cars[car].root->SetVisibility(false,true);
            stream(true);
            return;
        }
        if (back)
        {
            save();
            FPlatformMisc::RequestExit(false);
            return;
        }
        int d = int(right) - int(left);
        if (up || dn)
            menu = (menu + (up ? 2 : 1)) % 3;
        if (click && ux > 60 && ux < 510)
        {
            if (uy >= 329 && uy <= 386 && ux>=75 && ux<=485)
            {
                menu = 0;
                d = ux < 270 ? -1 : 1;
            }
            if (uy >= 439 && uy <= 485 && ux>=71 && ux<=485)
            {
                menu = 1;
                paint = FMath::Clamp(int((ux - 71) / 59), 0, 6);
                d = 7;
            }
            if (uy >= 533 && uy <= 585 && ux>=72 && ux<=488)
            {
                menu = 2;
                wrap = FMath::Clamp(int((ux - 72) / (car ? 104 : 139)), 0, car ? 3 : 2);
                d = car ? 4 : 3;
            }
            if (uy >= 656 && uy <= 727 && ux>=72 && ux<=488)
                enter = true;
        }
        if (press(EKeys::Q) || press(EKeys::E))
        {
            menu = 0;
            d = 1;
        }
        if (d)
        {
            if (menu == 1)
            {
                paint = (paint + d + 7) % 7;
                if (wrap == 3)
                    wrap = 0;
            }
            if (menu == 2)
                wrap = (wrap + d + (car ? 4 : 3)) % (car ? 4 : 3);
            select(car + (menu == 0 ? d : 0));
            ping = .102;
        }
        orbit += dt * (.041 + axis(EKeys::Gamepad_RightX) * 1.7 + 1.55 * (down(EKeys::X) - down(EKeys::Z)));
        if (down(EKeys::RightMouseButton))
        {
            float dx, dy;
            pc->GetInputMouseDelta(dx, dy);
            orbit += dx * .007;
        }
        if (enter)
        {
            choice = 0;
            go(false);
            toast(mobile ? TEXT("轻触参赛    或按住油门自由驾驶") : TEXT("原地按 ENTER 参赛    或按 W 自由驾驶"), 4.5);
        }
        if (m)
        {
            choice = 0;
            go(false);
            screen = Atlas;
        }
        return;
    }
    if (screen == Atlas)
    {
        if (m || back || b)
        {
            screen = Open;
            return;
        }
        if (!racing)
        {
            choice = (choice + int(dn || right) - int(up || left) + races.Num()) % races.Num();
            if (click && ux < 880)
                for (int j = 0; j < races.Num(); j++)
                    if ((eventIcon(j) - Pt(ux, uy)).Size() < 19)
                        choice = j;
            if (click && ux >= 909 && ux <= 1378 && uy >= 182 && uy <= 616 && int(uy-182)%55<49)
                choice = FMath::Clamp(int((uy - 182) / 55), 0, races.Num() - 1);
            if (enter || (click && ux >= 909 && ux <= 1110 && uy >= 667 && uy <= 732))
                navigate();
            if (press(EKeys::F) || press(EKeys::Gamepad_FaceButton_Left) ||
                (click && ux >= 1120 && ux <= 1378 && uy >= 667 && uy <= 732))
                go(true);
        }
        return;
    }
    if (screen == Podium)
    {
        if (click && uy > 610 && uy < 685)
        {
            if (ux > 75 && ux < 292)
                enter = true;
            if (ux >= 292 && ux < 454)
                m = true;
            if (ux >= 454 && ux <= 607)
                back = true;
        }
        if (enter)
        {
            go(true);
            return;
        }
        if (back || b || m)
        {
            screen = m ? Atlas : Open;
            cars[2].root->SetVisibility(false, true);
            s.speed = 0;
            s.elapsed = 0;
            s.gate = 1;
            history.Empty();
        }
        return;
    }
    if (screen == Photo)
    {
        if(landmark)
        {
            if(click && ux>=65 && ux<449 && uy>=52 && uy<=108 && int(ux-65)%131<122)
            {
                monumentView=int(ux-65)/131;
                orbit=monumentView==2?-.83:monumentView==1?.34:0.;
                tilt=0;zoom=monumentView==0?19.645:monumentView==1?6.7:11.;
            }
            if(back || b || enter)
            {
                landmark=false;refresh45=true;
                cars[car].root->SetVisibility(true,true);
                if(!enter)garage();
                else
                {
                    s=RunState();s.pos=Pt(25,171);camYaw=s.yaw=s.course=PI;
                    lastSafe=s;start=0;view=0;screen=Open;look=0;timer=0;notify=0;
                    stream(true);save();
                }
            }
            return;
        }
        orbit += dt * 1.4 * (down(EKeys::D) - down(EKeys::A) + axis(EKeys::Gamepad_RightX));
        tilt = FMath::Clamp(tilt + dt * (down(EKeys::W) - down(EKeys::S) + axis(EKeys::Gamepad_RightY)), .035, 1.48);
        zoom = FMath::Clamp(zoom + dt * 6 * (down(EKeys::Q) - down(EKeys::E) + axis(EKeys::Gamepad_LeftY)), 3.4, 22.);
        if (press(EKeys::H))
            hide = !hide;
        if (enter)
            FScreenshotRequest::RequestScreenshot(false);
        if (back || b || photo)
        {
            screen = Open;
            hide = false;
        }
        return;
    }
    if (screen == Break)
    {
        if (back || b)
        {
            screen = Open;
            return;
        }
        menu = (menu + int(dn) - int(up) + 8) % 8;
        if (click && ux >= 450 && ux <= 990 && uy >= 207 && uy < 623 && int(uy-207)%52<47)
        {
            menu = int((uy - 207) / 52);
            enter = true;
        }
        if (enter || left || right)
        {
            switch (menu)
            {
            case 0:
                screen = Open;
                break;
            case 1:
                screen = Atlas;
                break;
            case 2:
                garage();
                menu = 0;
                break;
            case 3:
                trans = (trans + (left ? 2 : 1)) % 3;
                s.gear = 1;
                break;
            case 4:
                guide = !guide;
                break;
            case 5:
                weatherLock = (weatherLock + (left ? 3 : 1)) % 4;
                if (weatherLock)
                    weather = weatherLock - 1;
                weatherClock = 32;
                break;
            case 6:
                if (credits >= 1500 && upgrades < 3)
                {
                    credits -= 1500;
                    upgrades++;
                    save();
                    ping = .35;
                }
                else
                    toast(TEXT("每次升级需要 1500 CR"));
                break;
            case 7:
                if (enter)
                {
                    save();
                    FPlatformMisc::RequestExit(false);
                }
                break;
            }
        }
        return;
    }
    if (back)
    {
        screen = Break;
        menu = 0;
        return;
    }
    if (photo)
    {
        screen = Photo;
        orbit = -2.43;
        tilt = .22;
        zoom = 6.8;
        return;
    }
    if (!racing)
    {
        int closest = -1;
        for (int j = 0; j < races.Num(); j++)
            if ((s.pos - races[j].path[0]).Size() < 13)
                closest = j;
        if (closest >= 0 && (press(EKeys::Enter) || context))
        {
            choice = closest;
            go(true);
            return;
        }
        if (press(EKeys::C) || press(EKeys::Gamepad_DPad_Down))
        {
            choice = 0;
            while (choice + 1 < races.Num() && best[choice] > 0)
                choice++;
            navigate();
        }
    }
    else if (press(EKeys::BackSpace))
    {
        go(true);
        return;
    }
    if (m)
    {
        screen = Atlas;
        return;
    }
    if (press(EKeys::V) || press(EKeys::Gamepad_DPad_Left))
        toast(racing ? TEXT("冲线见！") : TEXT("南校园见！    本地快捷语"));
    if (press(EKeys::T))
    {
        reset();
        return;
    }
    if (press(EKeys::Tab) || press(EKeys::Gamepad_RightShoulder))
        view = (view + 1) % 4;
    if (press(EKeys::H) || (press(EKeys::Gamepad_RightThumbstick) && !down(EKeys::Gamepad_LeftShoulder)))
        honk = .36;
    clutch = down(EKeys::LeftShift) || down(EKeys::Gamepad_LeftShoulder);
    if (trans && ((trans == 1) || clutch))
    {
        if (press(EKeys::E) || b)
            s.gear = FMath::Min(6, s.gear + 1);
        if (press(EKeys::Q) || press(EKeys::Gamepad_FaceButton_Left))
            s.gear = FMath::Max(abs(s.speed) > 3. ? 1 : 0, s.gear - 1);
    }
    if (start > 0)
        return;
    rewinding = (down(EKeys::R) || down(EKeys::Gamepad_FaceButton_Top)) && history.Num() > 1;
    throttle = FMath::Max(double(down(EKeys::W)), axis(EKeys::Gamepad_RightTriggerAxis));
    brake = FMath::Max(double(down(EKeys::S)), axis(EKeys::Gamepad_LeftTriggerAxis));
    turn = axis(EKeys::Gamepad_LeftX);
    turn = mobile && touch.steer != 0 ? touch.steer : (abs(turn) < .12 ? 0 : turn);
    if (down(EKeys::A) || down(EKeys::D))
        turn = down(EKeys::D) - down(EKeys::A);
    hand = down(EKeys::SpaceBar) || down(EKeys::Gamepad_FaceButton_Bottom);
    nos = down(EKeys::N) || down(EKeys::Gamepad_LeftThumbstick);
    look = mobile && touch.glance != 0 ? touch.glance : axis(EKeys::Gamepad_RightX) * 1.7;
    if (down(EKeys::Down) || axis(EKeys::Gamepad_RightY) < -.5)
        look = PI;
    else if (down(EKeys::Left) || down(EKeys::Right))
        look = (down(EKeys::Right) - down(EKeys::Left)) * PI * .5;
    if (press(EKeys::F) || (press(EKeys::Gamepad_RightThumbstick) && clutch))
    {
        if (car == 0 && s.nitroFull() && !rewinding)
        {
            s.n2 = 0;
            s.variant = random.RandRange(1, 2);
            s.flight = 3.2;
            s.speed = FMath::Max(s.speed, 18.);
            s.clean = 0;
            whoosh = 1;
            toast(s.variant == 1 ? TEXT("云端滑翔") : TEXT("空中翻滚"));
        }
        else
            toast(car ? TEXT("M4    按住 N 氮气增压") : TEXT("蓄满氮气后可飞行"));
    }
}
void FDrive::physics(double dt)
{
    double speed = abs(s.speed);
    double off = roadDistance(s.pos);
    double grip = (1 - .27 * wet) * (off > .7 ? .60 : 1.) * (1 + .035 * upgrades);
    bool flying = s.flight > 0;
    s.steer = Damp(s.steer, turn, mobile ? (turn == 0 ? 17. : 11.) : (turn == 0 ? 11 : 6.3), dt);
    bool slip = (brake > .14 || hand) && abs(s.steer) > .21 && s.speed > 6.4 && !flying;
    s.slide = Damp(s.slide, slip ? 1. : 0., slip ? 9. : 2.6, dt);
    double amount = FMath::Clamp(2.42 - speed * .042, .68, 2.24);
    double yawRate =
        s.steer * amount * Sat(speed * .2) * (s.speed < 0 ? -1 : 1) * (1 + .44 * s.slide) * (flying ? .53 : 1.);
    s.yaw = Turn(s.yaw + yawRate * dt);
    double diff = Turn(s.yaw - s.course);
    s.course = Turn(s.yaw - FMath::Clamp(diff * exp(-dt * Mix(10.8, 1.31, s.slide) * grip), -.96, .96));
    s.drifting = !flying && speed > 6 && abs(diff) > (s.drifting ? .105 : .153) && s.slide > .22;
    bool was = s.boost;
    // A held button must not burn each new fraction of nitro as it refills.
    if (!nos)
        s.waitForBoostRelease = false;
    else if (s.n2 <= 0)
        s.waitForBoostRelease = true;
    s.boost = !flying && nos && !s.waitForBoostRelease && s.speed >= 0;
    if (s.boost && !was)
        whoosh = 1;
    if (s.boost)
    {
        s.n2 = FMath::Max(0., s.n2 - dt * 24.);
        if (s.n2 == 0)
            s.waitForBoostRelease = true;
    }
    bool reverse = trans ? s.gear == 0 : (s.speed < -.12 || (s.speed < .1 && brake > .2 && !throttle));
    if (!trans)
    {
        int g = 1;
        while (g < 6 && speed > g * 11.4 + 4.)
            g++;
        s.gear = reverse ? 0 : g;
    }
    double acc = car ? 9.6 : 12.8;
    acc *= 1. + upgrades * .055;
    double pull = throttle, stop = brake;
    if (reverse && !trans)
    {
        pull = brake;
        stop = throttle;
    }
    if (slip && throttle > 0)
        stop *= .55;
    double force = pull * acc / (1. + speed * .021);
    if (trans)
    {
        if (trans == 2 && clutch)
            force = 0;
        else if (!reverse)
            force *=
                FMath::Clamp(1.17 - (s.gear - 1) * .17 + speed * .012, .2, 1.) * Sat((s.gear * 11.4 + 5. - speed) * .6);
    }
    double drag = .39 + .0017 * speed * speed + (hand ? 5. : 0) + (s.drifting ? 1.3 : 0);
    if (off > .55 && !flying)
        drag += speed * .29;
    double accel = (reverse ? -1 : 1) * force * (flying ? .45 : grip) + (s.boost ? 18 : 0);
    s.speed += accel * dt;
    s.speed = FMath::Sign(s.speed) * FMath::Max(0., abs(s.speed) - dt * (drag + stop * (flying ? 3. : 16.) * grip));
    if (!throttle && !brake && abs(s.speed) < .32)
        s.speed = 0;
    s.speed = FMath::Clamp(s.speed, -10., 78.);
    if (!s.boost && s.speed > 66.)
        s.speed = FMath::Max(66., s.speed - 8. * dt);
    if (flying)
    {
        s.flight = FMath::Max(0., s.flight - dt);
        s.air = sin(PI * s.flight / 3.2) * (s.variant == 1 ? 12.5 : 18.6);
        if (s.flight == 0)
        {
            shake = .24;
            s.skill += 500;
            s.chain++;
            chainTime = 2.3;
        }
    }
    Pt old = s.pos, delta = Dir(s.course) * s.speed * dt, p = old + delta;
    Pt nose = Dir(s.yaw) * 1.07;
    if (blocked(p, s.air) || blocked(p + nose, s.air, .82) || blocked(p - nose, s.air, .82))
    {
        if (blocked(old, s.air, .66))
        {
            reset();
            return;
        }
        Pt safe = old;
        // Slide along tangents and leave room to back out.
        if (!blocked(p + FMath::Sign(s.speed) * nose, s.air, .83) && !blocked(p, s.air))
            safe = p;
        else if (!blocked(Pt(p.X, old.Y) + FMath::Sign(s.speed) * nose, s.air, .88) && !blocked({p.X, old.Y}, s.air))
            safe = {p.X, old.Y};
        else if (!blocked(Pt(old.X, p.Y) + FMath::Sign(s.speed) * nose, s.air, .88) && !blocked({old.X, p.Y}, s.air))
            safe = {old.X, p.Y};
        p = safe;
        if (speed > 3 && hit <= 0)
        {
            shake = Sat(speed / 25);
            hit = .52;
            s.speed *= -.18;
            s.skill = s.chain = 0;
            toast(TEXT("发生碰撞    按住 R 倒转"), 1.5);
        }
        else if (safe == old)
            s.speed = 0;
        s.clean = 0;
    }
    s.pos = p;
    s.spin += s.speed * dt / .35;
    if (!flying && s.drifting)
    {
        double pts = abs(diff) * speed * dt * 28;
        s.skill += pts;
        s.chain = FMath::Min(4., s.chain + dt * .38);
        chainTime = 2.35;
    }
    // Charge from forward motion immediately. Steady driving earns a bonus
    // instead of gating the entire gauge on one uninterrupted straight.
    s.charging = !flying && !s.boost && hit <= 0 && s.speed >= 8. / 3.6 && p != old;
    const bool steady = s.charging && !s.drifting && off < .55 && !hand;
    s.clean = steady ? FMath::Min(RunState::SteadySeconds, s.clean + dt) : 0.;
    if (s.charging)
    {
        double rate = off < .55 ? 15. : 10.;
        if (s.drifting)
            rate = 32. + FMath::Min(16., abs(diff) * 24.);
        else if (s.clean >= RunState::SteadySeconds)
            rate = 20.;
        s.n2 = FMath::Min(100., s.n2 + dt * rate);
    }
    if (chainTime <= 0 && s.skill > 1)
    {
        int gain = int(s.skill * (1 + s.chain));
        xp += gain / 6;
        credits += gain / 12;
        s.skill = s.chain = 0;
        toast(FString::Printf(TEXT("技巧结算  +%d XP"), gain / 6));
    }
    if (off < -.4 && hit <= 0 && !flying)
        lastSafe = s;
    if (racing)
    {
        s.elapsed += dt;
        Stage& a = races[choice];
        Pt target = a.path[s.gate];
        Pt dir = (target - a.path[s.gate - 1]).GetSafeNormal();
        double side = abs((p - target) ^ dir);
        bool passed = (((old - target) | dir) <= 0 && ((p - target) | dir) >= 0 && side < 5.6);
        if (passed || ((p - target).Size() < (s.gate + 1 == a.path.Num() ? 1.35 : 3.65) && ((p - old) | dir) >= 0))
        {
            s.gate++;
            ping = .16;
            if (s.gate == a.path.Num())
            {
                finish();
                return;
            }
            if (choice == 2 && s.gate == 20)
                toast(TEXT("最后一圈"), 1.5);
        }
    }
    else
    {
        if (!route.IsEmpty() && (route[0] - p).Size() < 8)
            route.RemoveAt(0);
        if (!route.IsEmpty() && autoNav <= 0)
        {
            double savedNotice = notify, savedPing = ping;
            FString prior = message;
            navigate();
            notify = savedNotice;
            ping = savedPing;
            message = prior;
        }
        if (old.Y < -152 && p.Y >= -152 && abs(p.X + 2.6) < 6)
        {
            trap = FMath::Max(trap, speed * 3.6);
            toast(
                FString::Printf(TEXT("南门测速    %.0f KM/H    %d 星"), speed * 3.6, 1 + (speed > 26) + (speed > 36)));
        }
        if (abs(p.Y - 84) < 14 && p.X > 280 && p.X < 570)
        {
            if (s.drifting)
                driftZone += speed * abs(diff) * dt * 120;
        }
        else if (driftZone > 0)
        {
            slideBest = FMath::Max(slideBest, driftZone);
            toast(FString::Printf(TEXT("东园漂移区    %.0f 分"), driftZone));
            driftZone = 0;
        }
    }
}
void FDrive::advance(double dt)
{
    frame++;
    clock += dt;
    if (frame > 60)
    {
        avg += dt;
        maxdt = FMath::Max(dt, maxdt);
    }
    dt = FMath::Clamp(dt, .0001, .075);
    notify -= dt;
    feedback-=dt;
    ping = FMath::Max(0., ping - dt);
    honk = FMath::Max(0., honk - dt);
    if (test)
        runTests();
    if (test == 3)
        return;
    if (groundReady < 1 && veil > 0)
    {
        stream(false);
        detailStream();
        audio();
        return;
    }
    veil = FMath::Max(0., veil - dt * 4.5);
    if (!test || test == 2 || test == 4 || test == 6)
        inputs(dt);
    if (veil > 0 && groundReady < 1)
    {
        audio();
        return;
    }
    if (screen == Showroom || landmark)
        stream(false);
    if (screen == Open || screen == Showroom)
    {
        if (!weatherLock && screen == Open && (weatherClock -= dt) < 0)
        {
            weather = (weather + random.RandRange(1, 2)) % 3;
            weatherClock = random.FRandRange(40, 85);
        }
        wet = Damp(wet, weather == 2 ? 1. : 0., .36, dt);
        cloud = Damp(cloud, weather == 0 ? 0. : 1., .31, dt);
    }
    if (screen == Open)
    {
        autoNav -= dt;
        timer += dt;
        hit = FMath::Max(0., hit - dt);
        chainTime -= dt;
        if (start > 0)
        {
            double prior = start;
            start = FMath::Max(0., start - dt);
            if (int(start) != int(prior))
                ping = .17;
            if (start == 0)
            {
                toast(TEXT("出发"), .7);
                throttle = brake = turn = 0;
                hand = nos = false;
            }
        }
        else if (rewinding)
        {
            rewTimer += dt * 90;
            while (rewTimer >= 1 && history.Num())
            {
                s = history.Pop(EAllowShrinking::No);
                rewTimer -= 1;
            }
            if (history.IsEmpty())
                rewinding = false;
            hit = 0;
            camYaw = s.yaw;
            notify = 0;
        }
        else
        {
            cooldown -= dt;
            if (cooldown <= 0)
            {
                history.Add(s);
                if (history.Num() > 265)
                    history.RemoveAt(0, 1, EAllowShrinking::No);
                cooldown = 1. / 32.;
            }
            int steps = FMath::CeilToInt(dt * 120);
            for (int i = 0; i < steps && screen == Open; i++)
                physics(dt / steps);
        }
        stream(false);
    }
    shake = Damp(shake, 0, 5., dt);
    whoosh = Damp(whoosh, 0, 3., dt);
    if (screen == Open || screen == Showroom)
        undergrowth();
    detailStream();
    render(dt);
    audio();
}
static void quad(FProcMeshSection& q, V3 a, V3 b, V3 c, V3 d)
{
    int i = q.ProcVertexBuffer.Num();
    for (V3 p : {a, b, c, d})
    {
        auto& v = q.ProcVertexBuffer.AddDefaulted_GetRef();
        v.Position = p;
        v.Normal = V3::UpVector;
        q.SectionLocalBox += p;
    }
    q.ProcIndexBuffer.Append({uint32(i), uint32(i + 1), uint32(i + 2), uint32(i), uint32(i + 2), uint32(i + 3)});
}
void FDrive::effects()
{
    FProcMeshSection cyan, lime, path, banner[2];
    auto gate = [&](Pt p, Pt direction, bool end) {
        Pt side = Pt(direction.Y, -direction.X);
        for (double j : {-1., 1.})
        {
            Pt q = p + side * (j * 3.55);
            V3 a = W(q, height(q)), b = a + W(side * j * .4, 0), up(0, 0, end ? 490 : 350);
            quad(end ? lime : cyan, a, b, b + up, a + up + V3(0, 0, 29));
            quad(lime, a + up * .75 - W(side * j * .1, 0), a + up * .75 + W(side * j * .7, 0),
                 a + up * .79 + W(side * j * .7, 0), a + up * .79 - W(side * j * .1, 0));
            if (j > 0 && end)
            {
                quad(lime, a + up, a + up - W(side * 7.1, 0), a + up - W(side * 7.1, 0) + V3(0, 0, 10),
                     a + up + V3(0, 0, 10));
                V3 stepAcross = W(-side * (7.1 / 24), 0), stepUp(0, 0, 29.58);
                for (int row = 0; row < 2; row++)
                    for (int col = 0; col < 24; col++)
                    {
                        V3 startSquare = a + up + col * stepAcross - (row + 1) * stepUp;
                        quad(banner[(row + col) % 2], startSquare, startSquare + stepAcross,
                             startSquare + stepAcross + stepUp, startSquare + stepUp);
                    }
            }
        }
    };
    if (screen != Showroom && screen != Photo && screen != Podium)
    {
        Pt from = s.pos;
        TArray<Pt> way = route;
        if (racing)
        {
            auto& a = races[choice];
            for (int j = s.gate; j < a.path.Num() && j < s.gate + 5; j++)
                way.Add(a.path[j]);
            gate(way[0], (way[0] - a.path[s.gate - 1]).GetSafeNormal(), way.Num() == 1);
            from = Closest(s.pos, a.path[s.gate - 1], way[0]);
        }
        else
            for (auto& a : races)
                if ((a.path[0] - s.pos).Size() < 105)
                    gate(a.path[0], (a.path[1] - a.path[0]).GetSafeNormal(), true);
        if (guide)
        {
            double dist = 3.;
            for (int j = 0; j < way.Num(); j++)
            {
                Pt f = (way[j] - from).GetSafeNormal(), side(f.Y, -f.X);
                double len = (way[j] - from).Size();
                bool warn = j + 1 < way.Num() && (f | (way[j + 1] - way[j]).GetSafeNormal()) < .86;
                for (; dist < len; dist += 4.3)
                {
                    Pt p = from + f * dist;
                    if ((s.pos - p).Size() > 90)
                        break;
                    auto& part = warn && len - dist < s.speed * s.speed * .037 ? lime : path;
                    for (double sign : {1., -1.})
                    {
                        Pt a = p + side * .47 * sign - f * .29;
                        V3 v = W(p, height(p) + .122), b = W(a, height(a) + .122);
                        quad(part, v, b, b - W(f * .16, 0), v - W(f * .16, 0));
                    }
                }
                if (dist < len)
                    break;
                dist -= len;
                from = way[j];
            }
        }
    }
    if (s.boost || s.flight > 0)
    {
        for (double side : {-1., 1.})
        {
            V3 base = W(s.pos + Dir(s.yaw + PI / 2) * side * .41 - Dir(s.yaw) * 2.19, height(s.pos) + s.air + .47);
            V3 d = W(-Dir(s.yaw) * (1.6 + .34 * sin(clock * 58)), s.flight > 0 ? -.45 : .02);
            quad(cyan, base - V3(0, 0, 6), base + V3(0, 0, 6), base + d + V3(0, 0, 1), base + d);
        }
    }
    markers->SetProcMeshSection(0, cyan);
    markers->SetProcMeshSection(1, lime);
    markers->SetProcMeshSection(2, path);
    for (int i = 0; i < 2; i++)
    {
        markers->SetProcMeshSection(3 + i, banner[i]);
        markers->SetMaterial(3 + i, checkers[i]);
    }
    markers->SetMaterial(0, flags);
    markers->SetMaterial(1, gold);
    markers->SetMaterial(2, arrow);
}
void FDrive::render(double dt)
{
    clouds->SetScalarParameterValue(TEXT("Cloud"), cloud);
    sun->SetIntensity(Mix(8.15, .97, cloud));
    sky->SetIntensity(Mix(.89, .96, cloud));
    fog->SetFogDensity(.018 + cloud * .021 + wet * .039);
    fog->SetFogInscatteringColor(Col(.38f, .49f, .62f) * float(1. - .63 * cloud));
    for (int i = 1; i <= 3; i++)
        shaders[i]->SetScalarParameterValue(TEXT("Wet"), wet);
    Pt f = Dir(s.yaw), right(f.Y, -f.X);
    double z = height(s.pos) + s.air;
    double pitch = atan((height(s.pos + f * 1.44) - height(s.pos - f * 1.44)) / 2.88) * Deg;
    double roll = atan((height(s.pos - right * .85) - height(s.pos + right * .85)) / 1.7) * Deg;
    if (s.flight > 0)
    {
        double t = 1. - s.flight / 3.2;
        pitch = cos(t * PI) * sin(PI * t) * 24.;
        double r = Sat((t - .15) / .7);
        roll = s.variant == 1 ? sin(t * PI * 2) * 9. : 360 * r * r * (3 - 2 * r);
    }
    auto& v = cars[car];
    V3 center = W(s.pos, z + .56);
    FRotator rot(pitch, s.yaw * Deg, roll + s.steer * Sat(s.speed / 10) * 1.85);
    v.root->SetWorldLocationAndRotation(center - rot.RotateVector(V3(0, 0, 56)), rot);
    v.glass->SetScalarParameterValue(TEXT("Opacity"), view == 2 && screen == Open ? .105 : .47);
    v.tail->SetScalarParameterValue(TEXT("Brake"), brake > .1 || hand ? 1. : 0.);
    for (int i = 0; i < 4; i++)
        if (v.wheels[i])
            v.wheels[i]->SetRelativeRotation(FRotator(-s.spin * Deg, i < 2 ? s.steer * 27 : 0, 0));
    if (racing || screen == Podium)
    {
        auto& a = races[choice];
        double d = a.progress(s.elapsed);
        Pt p = a.at(d), axis = (a.at(d + 2) - a.at(d - 2)).GetSafeNormal();
        Pt offset = Pt(axis.Y, -axis.X) * (1.22 + 1.10 * Sat(1 - d / 22.));
        p += offset * (blocked(p + offset, 0., 1.) ? .22 : 1.);
        cars[2].root->SetWorldLocationAndRotation(W(p, height(p)), FRotator(0, Angle(axis) * Deg, 0));
        for (auto* w : cars[2].wheels)
            if (w)
                w->SetRelativeRotation(FRotator(-d / .35 * Deg, 0, 0));
    }
    auto* lens = cam->GetCameraComponent();
    double vel = abs(s.speed);
    V3 eye, aim;
    double fov = 69;
    if(landmark)
    {
        const bool wide=monumentView==0;
        const Pt focus(1,monumentView==2?132.6:150.);
        const double zFocus=wide?13.35:monumentView==1?13.07:24.6;
        aim=W(focus,zFocus);
        eye=W(focus+Dir(orbit)*zoom,zFocus+zoom*((wide?-.188:monumentView==1?-.2:-.18)+tilt));
        fov=wide?FMath::Clamp(2.*Deg*atan(.299*(1440.+2*hw)/810.),59.,86.):monumentView==1?49:54;
    }
    else if (screen == Showroom || screen == Photo || screen == Podium)
    {
        double a = screen == Podium ? 1.1 + clock * .13 : orbit;
        double radius = screen == Podium ? 6.5 : zoom;
        V3 offset = W(Dir(s.yaw + a) * cos(tilt) * radius, radius * sin(tilt));
        eye = center + offset;
        aim = center + V3(0, 0, 6);
        fov = screen == Showroom ? 57 : 55;
        if (screen == Showroom || screen == Podium)
        {
            V3 r = (V3::UpVector ^ (aim - eye)).GetSafeNormal();
            aim -= r * radius * 16.1;
            aim.Z += 4;
        }
    }
    else
    {
        camYaw = Turn(camYaw + Turn(s.yaw - Turn(s.yaw - s.course) * .26 - camYaw) * Sat(1. - exp(-dt * 7.4)));
        double a = camYaw + look;
        Pt face = Dir(a);
        double distance = view == 1 ? 4.9 : 6.85;
        if (mobile && view == 0)
            distance += .82 + Sat(hw / 220.) * .84;
        double level = view == 1 ? 1.42 : 2.22;
        fov = (view == 2 ? 88 : 70) + Sat(vel / 48.) * 8 + (s.boost ? 8. : 0);
        if (view <= 1)
        {
            double safe = distance;
            for (double j = 1.8; j < distance; j += .42)
                if (blocked(s.pos - face * j, s.air + .95, .18))
                {
                    safe = FMath::Max(2.85, j - .41);
                    break;
                }
            Pt q = s.pos - face * safe;
            eye = W(q, FMath::Max(z + level + (height(q) - height(s.pos)) * .65, height(q) + 1.2));
            aim = W(s.pos + face * 5., z + .62 + sin(pitch / Deg) * 4.6);
            if (mobile && view == 0)
                aim.Z -= 22;
            if (s.flight > 0)
            {
                aim.Z -= s.air * 26.;
                eye.Z += s.air * 21.;
            }
        }
        else
        {
            Pt q = s.pos + (view == 2 ? (-right * .363 - f * .11) : f * .98);
            eye = W(q, z + (view == 2 ? (car ? 1.105 : 1.018) : .99));
            aim = eye + W(Dir(s.yaw + look) * 10, sin(pitch / Deg) * 10 - .67);
        }
        eye.Z += sin(clock * 80) * shake * 10;
    }
    cam->SetActorLocationAndRotation(eye, (aim - eye).Rotation());
    lens->SetFieldOfView(Damp(lens->FieldOfView, fov, 11, dt));
    auto& pp = lens->PostProcessSettings;
    pp.bOverride_AutoExposureBias = true;
    pp.AutoExposureBias = mobile ? .13f : -.075f;
    pp.bOverride_VignetteIntensity = true;
    pp.VignetteIntensity = screen == Showroom ? .43f : .31f;
    pp.bOverride_MotionBlurAmount = true;
    pp.MotionBlurAmount = s.boost ? .32f : .14f;
    pp.bOverride_BloomIntensity = true;
    pp.BloomIntensity = .37f;
    pp.bOverride_SceneFringeIntensity = true;
    pp.SceneFringeIntensity = s.boost ? 1.1f : .0f;
    dome->SetWorldLocation(eye);
    effects();
    trailFX();
}
#include "Trail.inl"
#include "Audio.inl"
#include "Tests.inl"
