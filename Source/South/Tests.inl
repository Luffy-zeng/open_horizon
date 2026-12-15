void FDrive::runTests()
{
    if (test == 6)
    {
        touch = {};
        for (auto& c : touches)
            c.held = false;
        steeringFinger=-1;wheelAngle=0;
        if (groundReady < 1 && veil > 0)
            return;
        auto hold = [&](int id, double x, double y) { finger(id, Pt(x, y), true, false); };
        auto checkState = [&](const TCHAR* name, bool ok) {
            UE_LOG(LogTemp, Display, TEXT("TOUCH %s %s"), name, ok ? TEXT("PASS") : TEXT("FAIL"));
        };
        auto shot = [&](const TCHAR* name) {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / name), true, false);
        };
        ++step;
        double e = hw * .8;
        if (step == 32) hold(0, 255, 693);
        if (step == 41) checkState(TEXT("garage"), screen == Open && car == 0);
        if (step >= 42 && step < 137) hold(0, 1298 + e, 647);
        if (step == 96) shot(TEXT("Mobile.png"));
        if (step == 118)
        {
            checkState(TEXT("gas"), s.speed > 2);
            hold(1, 194 - e, 621);
            hold(1, 286 - e, 622);
            hold(2, 1104 + e, 674);
        }
        if (step == 119) checkState(TEXT("multi"), throttle > .9 && brake > .9 && turn > .5);
        if (step == 120) checkState(TEXT("release"), turn == 0 && brake == 0);
        if (step == 138)
        {
            s.n2 = 100;
            hold(0, 1150 + e, 503);
        }
        if (step == 139) checkState(TEXT("boost"), s.boost && s.n2 < 100);
        if (step == 147)
        {
            s.n2 = 100;
            hold(0, 1323 + e, 461);
        }
        if (step == 148) checkState(TEXT("flight"), s.flight > 0 && s.n2 < 1);
        if (step == 215) shot(TEXT("MobileFly.png"));
        if (step == 225) hold(0, 1090 + e, 201);
        if (step == 228)
        {
            checkState(TEXT("pause"), screen == Break);
            hold(0, 515, 656);
        }
        if (step == 231)
        {
            checkState(TEXT("quality"), economy);
            hold(0, 654, 289);
        }
        if (step == 235)
        {
            checkState(TEXT("atlas"), screen == Atlas);
            hold(0, 1230, 701);
        }
        if (step == 260)
        {
            checkState(TEXT("race"), screen == Open && racing);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (test == 5)
    {
        if (frame == 2)
        {
            select(1);
            choice = 1;
            go(false);
            UE_LOG(LogTemp, Display, TEXT("GT4 factory selected %s"),
                   wrap == 3 && cars[1].factory[4] ? TEXT("PASS") : TEXT("FAIL"));
            orbit = .64;
            tilt = .15;
            zoom = 7.8;
        }
        if (groundReady < 1 && veil > 0)
            return;
        if (frame == 45)
        {
            throttle = 1;
            timer = 15;
            stamp = frame;
            avg = 0;
        }
        if (frame > 45 && s.speed > 21)
            throttle = .09;
        if (frame == 111 || frame == 258 || frame == 466)
        {
            FScreenshotRequest::RequestScreenshot(
                FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() /
                                                  FString::Printf(TEXT("Garden%d.png"), frame)),
                true, false);
        }
        if (frame == 535)
        {
            UE_LOG(LogTemp, Display, TEXT("GT4 DRIVE frames %d seconds %.2f Y %.1f speed %.1f"), frame - 60, avg,
                   s.pos.Y, s.speed);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (test == 4)
    {
        // Run a complete event in real time, through the input stack and the real renderer.
        auto send = [&](FKey k, bool pressed) {
            pc->InputKey(
                FInputKeyEventArgs::CreateSimulated(k, pressed ? IE_Pressed : IE_Released, pressed ? 1.f : 0.f));
        };
        if (frame > 3100)
        {
            UE_LOG(LogTemp, Error, TEXT("END2END TIMEOUT step %d"), step);
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (groundReady < 1 && veil > 0)
            return;
        if (step == 0 && frame > 35)
        {
            send(EKeys::Enter, true);
            step++;
            stamp = frame;
        }
        else if (step == 1 && screen == Open)
        {
            send(EKeys::Enter, false);
            step++;
            stamp = frame;
        }
        else if (step == 2 && frame - stamp > 12)
        {
            send(EKeys::Enter, true);
            step++;
        }
        else if (step == 3 && racing)
        {
            send(EKeys::Enter, false);
            send(EKeys::W, true);
            step++;
        }
        else if (step == 4 && screen == Podium)
        {
            send(EKeys::W, false);
            step++;
            stamp = frame;
            UE_LOG(LogTemp, Display, TEXT("END2END race %s time %.3f, CR %d, XP %d"), won ? TEXT("PASS") : TEXT("FAIL"),
                   s.elapsed, credits, xp);
            credits = xp = medals = 0;
            best[0] = 0;
            save(true);
            UE_LOG(LogTemp, Display, TEXT("END2END save %s"),
                   credits == 2500 && xp == 1000 && medals == 1 && best[0] > 10 ? TEXT("PASS") : TEXT("FAIL"));
        }
        else if (step == 5 && frame - stamp > 25)
        {
            FScreenshotRequest::RequestScreenshot(
                FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Win.png")), true, false);
            step++;
        }
        else if (step == 6 && frame - stamp > 39)
        {
            send(EKeys::M, true);
            step++;
        }
        else if (step == 7 && screen == Atlas)
        {
            send(EKeys::M, false);
            step++;
            stamp = frame;
        }
        else if (step == 8 && frame - stamp > 12)
        {
            UE_LOG(LogTemp, Display, TEXT("END2END next event PASS"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (test == 3)
    {
        if (frame == 2)
        {
            // A closed loop driver uses only throttle, steering and brake. No warps to checkpoints.
            for (int c = 0; c < 2; c++)
                for (int j = 0; j < races.Num(); j++)
                {
                    car = c;
                    choice = j;
                    screen = Open;
                    s = RunState();
                    racing = true;
                    start = 0;
                    auto& a = races[j];
                    s.pos = a.path[0];
                    s.yaw = s.course = Angle(a.path[1] - s.pos);
                    lastSafe = s;
                    int hits = 0;
                    double top = 0, longest = 0, drift = 0;
                    int previous = 1;
                    for (int i = 0; i < 120 * 260 && racing; i++)
                    {
                        int g = s.gate;
                        if (g > previous)
                        {
                            previous = g;
                            longest = s.elapsed;
                        }
                        if (s.elapsed - longest > 30)
                            break;
                        Pt q = Closest(s.pos, a.path[g - 1], a.path[g]);
                        double rem = (q - a.path[g]).Size(), d = a.lengths[g] - rem;
                        double lookAhead = FMath::Clamp(3. + s.speed * .25, 3., 13.);
                        Pt target = a.at(d + lookAhead);
                        double error = Turn(Angle(target - s.pos) - s.yaw);
                        double limit = 41;
                        for (int k = g; k + 1 < a.path.Num(); k++)
                        {
                            double ahead = a.lengths[k] - d;
                            if (ahead > 115)
                                break;
                            double bend =
                                abs(Turn(Angle(a.path[k + 1] - a.path[k]) - Angle(a.path[k] - a.path[k - 1])));
                            if (bend < .055)
                                continue;
                            double maxCorner = FMath::Clamp(5.5 / pow(bend, .91) + 2.7, 5.5, 37.);
                            limit = FMath::Min(limit, sqrt(maxCorner * maxCorner + FMath::Max(ahead - 6., 0.) * 19.));
                        }
                        turn = FMath::Clamp(error * 3., -1., 1.);
                        throttle = Sat((limit - s.speed) * .47);
                        brake = Sat((s.speed - limit) * .28);
                        if (hit > 0)
                            hit -= 1. / 120;
                        double prevHit = hit;
                        physics(1. / 120);
                        top = FMath::Max(s.speed, top);
                        if (s.drifting)
                            drift += 1. / 120;
                        if (hit > prevHit)
                            hits++;
                    }
                    UE_LOG(LogTemp, Display,
                           TEXT("PACE car%d route%d %s gate %d/%d secs %.1f target %.1f hits %d peak %.1f drift %.1f "
                                "position %.1f %.1f"),
                           c, j, !racing ? TEXT("PASS") : TEXT("FAIL"), s.gate, a.path.Num(), s.elapsed, a.goal, hits,
                           top, drift, s.pos.X, s.pos.Y);
                }
            FPlatformMisc::RequestExit(false);
        }
        return;
    }

    if (test == 2)
    {
        if (veil > 0 && groundReady < 1)
        {
            --frame; // Input is suspended during travel, so suspend the input timeline as well.
            return;
        }
        auto keyEvent = [&](FKey k, int when, int len = 2) {
            if (frame == when || frame == when + len)
                pc->InputKey(FInputKeyEventArgs::CreateSimulated(k, frame == when ? IE_Pressed : IE_Released,
                                                                 frame == when ? 1.f : 0.f));
        };
        keyEvent(EKeys::D, 15);
        keyEvent(EKeys::Enter, 32);
        keyEvent(EKeys::W, 40, 120);
        keyEvent(EKeys::R, 100, 22);
        keyEvent(EKeys::M, 165);
        keyEvent(EKeys::Down, 176);
        keyEvent(EKeys::F, 190);
        keyEvent(EKeys::Escape, 215);
        keyEvent(EKeys::Escape, 224);
        keyEvent(EKeys::P, 235);
        keyEvent(EKeys::P, 249);
        if (frame == 282)
        {
            screen = Open;
            racing = false;
            car = 0;
            select(0);
            s.n2 = 100;
            start = 0;
            choice = 0;
            go(false);
            s.n2 = 100;
            s.speed = 20;
        }
        keyEvent(EKeys::F, 285);
        if (frame % 10 == 0)
            UE_LOG(LogTemp, Display,
                   TEXT("CONTROL %d screen=%d car=%d race=%d option=%d speed=%.2f y=%.2f rev=%d flight=%.2f gas=%.2f"),
                   frame, int(screen), car, int(racing), choice, s.speed, s.pos.Y, int(rewinding), s.flight, s.n2);
        if (frame == 220 || frame == 242 || frame == 350)
            FScreenshotRequest::RequestScreenshot(
                FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FString::Printf(TEXT("QA%d.png"), frame)),
                true, false);
        if (frame == 372)
        {
            UE_LOG(LogTemp, Display, TEXT("CONTROL FlightKey %s"),
                   s.flight > 0 && s.n2 == 0 ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (frame == 4)
    {
        auto expect = [&](bool ok, const TCHAR* name) {
            UE_LOG(LogTemp, Display, TEXT("RULE %s %s"), name, ok ? TEXT("PASS") : TEXT("FAIL"));
        };
        choice = 0;
        // Start from the real south gate with an empty tank and only the gas pedal.
        for (int model = 0; model < 2; ++model)
        {
            car = model;
            for (int hz : {30, 60, 120})
            {
                go(false);
                throttle = 1;
                int ticks = 0;
                const int substeps = 120 / hz;
                while (!s.nitroFull() && ticks < 8 * hz)
                {
                    for (int k = 0; k < substeps; ++k)
                        physics(1. / (hz * substeps));
                    ++ticks;
                }
                UE_LOG(LogTemp, Display, TEXT("NITRO car=%d Hz=%d time=%.3f charge=%.1f speed=%.1f"),
                       model, hz, double(ticks) / hz, s.n2, s.speed * 3.6);
                expect(s.nitroFull() && s.n2 == 100 && ticks > 5 * hz && ticks < 6 * hz,
                       *FString::Printf(TEXT("GasOnlyFull%dAt%d"), model, hz));
                for (int i = 0; i < 30; ++i)
                    physics(1. / 120);
                expect(s.n2 == 100, TEXT("NitroCapped"));
            }
        }
        car = 0;
        go(false);
        throttle = 0;
        for (int i = 0; i < 180; ++i)
            physics(1. / 120);
        expect(s.n2 == 0, TEXT("NoIdleCharge"));
        s.speed = -5;
        for (int i = 0; i < 60; ++i)
            physics(1. / 120);
        expect(s.n2 == 0, TEXT("NoReverseCharge"));
        go(false);
        nos = true;
        throttle = 1;
        for (int i = 0; i < 120; ++i)
            physics(1. / 120);
        expect(!s.boost && s.n2 > 8 && s.waitForBoostRelease, TEXT("EmptyButtonDoesNotDrainRefill"));
        nos = false;
        physics(1. / 120);
        nos = true;
        physics(1. / 120);
        expect(s.boost, TEXT("ReleaseAndPressBoost"));
        for (int i = 0; i < 150; ++i)
            physics(1. / 120);
        expect(!s.boost && s.waitForBoostRelease && s.n2 > 4, TEXT("RefillAfterDepletion"));
        nos = false;
        go(false);
        s.speed = 11;
        throttle = .065;
        for (int i = 0; i < 120; i++)
            physics(1. / 120);
        expect(s.n2 > 14.9 && s.n2 < 15.1, TEXT("ImmediateCharge"));
        const double savedNitro = s.n2;
        s.speed = 0;
        throttle = 0;
        for (int i = 0; i < 120; ++i)
            physics(1. / 120);
        expect(s.n2 == savedNitro && s.clean == 0, TEXT("StopKeepsNitro"));
        hit = .5;
        s.speed = 11;
        physics(1. / 120);
        expect(s.n2 == savedNitro, TEXT("CollisionPauseKeepsNitro"));
        hit = 0;
        throttle = .065;
        for (int i = 0; i < 360; i++)
            physics(1. / 120);
        expect(s.n2 > savedNitro + 49.9 && s.n2 < savedNitro + 50.1, TEXT("SteadyDrivingBonus"));
        double last = s.n2;
        throttle = .7;
        turn = 1;
        brake = .3;
        for (int i = 0; i < 53; i++)
            physics(1. / 120);
        expect(s.n2 > last + 9 && s.drifting, TEXT("BrakeDriftCharge"));
        s = RunState();
        s.speed = 20;
        s.n2 = 100;
        turn = 0;
        brake = 0;
        throttle = 0;
        nos = true;
        for (int i = 0; i < 120; i++)
            physics(1. / 120);
        expect(s.n2 > 75.9 && s.n2 < 76.1 && s.speed > 33, TEXT("NitroAcceleration"));
        nos = false;
        for (int j = 1; j <= 2; j++)
        {
            s = RunState();
            s.variant = j;
            s.flight = 3.2;
            s.speed = 14;
            double top = 0;
            for (int i = 0; i < 400; i++)
            {
                physics(1. / 120);
                top = FMath::Max(top, s.air);
            }
            expect(top > 10 && s.air < .003 && s.flight == 0 && s.n2 < 3, j == 1 ? TEXT("GlideLanding") : TEXT("RollLanding"));
        }
        choice = 0;
        go(true);
        start = 0;
        throttle = 1;
        for (int i = 0; i < 2600 && racing; i++)
            physics(1. / 120);
        expect(screen == Podium && won && credits > 0, TEXT("FullDragRace"));
        UE_LOG(LogTemp, Display, TEXT("SOUTH finish time=%.4f gate=%d"), s.elapsed, s.gate);
        for (int j = 0; j < races.Num(); j++)
        {
            choice = j;
            racing = true;
            screen = Open;
            s = RunState();
            throttle = 0;
            auto& a = races[j];
            for (int i = 1; i < a.path.Num() && racing; i++)
            {
                Pt d = (a.path[i] - a.path[i - 1]).GetSafeNormal();
                s.yaw = s.course = Angle(d);
                s.pos = a.path[i] - d * .05;
                s.speed = 17;
                physics(.01);
            }
            expect(screen == Podium, *FString::Printf(TEXT("OrderedGates%d"), j));
        }
        for (int j = 0; j < races.Num(); j++)
        {
            choice = j;
            s.pos = races[0].path[0];
            navigate();
            expect(route.Num() > 1 && (route.Last() - races[j].path[0]).Size() < 1.,
                   *FString::Printf(TEXT("GPS%d"), j));
        }
        choice = 0;
        car = 0;
        xp = credits = medals = 0;
        for (double& t : best)
            t = 0;
        throttle = brake = turn = 0;
        select(0);
        garage();
    }

    if (frame == 45 || frame == 95 || frame == 139 || frame == 191 || frame == 241 || frame == 317 || frame == 377)
    {
        FString out =
            FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FString::Printf(TEXT("View%d.png"), frame));
        FScreenshotRequest::RequestScreenshot(out, true, false);
        UE_LOG(LogTemp, Display, TEXT("SOUTH shot %d x=%.1f y=%.1f speed=%.2f air=%.2f"), frame, s.pos.X, s.pos.Y,
               s.speed, s.air);
    }
    if (frame == 54)
    {
        select(1);
        paint = 2;
        wrap = 3;
        select(1);
        orbit = .89;
    }
    if (frame == 100)
    {
        orbit = 2.43;
    }
    if (frame == 121)
        FScreenshotRequest::RequestScreenshot(
            FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("GT4rear.png")), true, false);
    if (frame == 123)
    {
        choice = 1;
        go(false);
        throttle = 1;
    }
    if (frame == 145)
    {
        screen = Atlas;
    }
    if (frame == 197)
    {
        go(true);
        start = 0;
        weather = 2;
        cloud = .99;
        wet = .96;
        throttle = 1;
    }
    if (frame == 248)
    {
        choice = 0;
        select(0);
        wrap = 2;
        select(0);
        go(false);
        s.n2 = 100;
        s.speed = 32;
        nos = true;
        weather = 0;
        cloud = wet = 0;
    }
    if (frame == 325)
    {
        s.variant = 2;
        s.flight = 2.38;
        nos = false;
    }
    if (frame == 394)
    {
        weather = 1;
        cloud = 1.;
        wet = .03;
        choice = 0;
        go(false);
        s.pos = Pt(-6, -308);
        s.speed = 24;
        throttle = .64;
        turn = 0;
        weatherClock = 51;
    }
    if (frame == 418)
    {
        turn = 1;
        brake = .44;
        hand = true;
    }
    if (frame > 418 && !step && s.drifting && s.n2 > 4)
    {
        step = 1;
        stamp = frame;
        FScreenshotRequest::RequestScreenshot(
            FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Slide.png")), true, false);
        UE_LOG(LogTemp, Display, TEXT("SOUTH active drift %d %.1f N2"), int(s.drifting), s.n2);
    }
    if ((step && frame > stamp + 12) || frame > 515)
    {
        UE_LOG(LogTemp, Display, TEXT("RULE VisualDrift %s"), step ? TEXT("PASS") : TEXT("FAIL"));
        UE_LOG(LogTemp, Display, TEXT("SOUTH PERF %.2f fps max %.3fs"), (frame - 60) / avg, maxdt);
        FPlatformMisc::RequestExit(false);
    }
}
