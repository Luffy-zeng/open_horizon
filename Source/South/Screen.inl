namespace Tone
{
static Col ink(.007f, .013f, .025f), paper(.94f, .974f, 1), glass(.004f, .009f, .019f, .86f), mute(.53f, .63f, .71f),
    acid(.69f, .99f, .055f), aqua(.04f, .89f, .92f), red(1, .15f, .05f);
static Col fade(Col c, double alpha)
{
    c.A = alpha;
    return c;
}
static FString time(double t)
{
    return FString::Printf(TEXT("%02d:%05.2f"), int(t / 60), fmod(t, 60.));
}
} // namespace Tone
void FDrive::loadFont()
{
    auto bytes = Bytes(TEXT("Type.bin"));
    Reader r{bytes.GetData()};
    int dim = r.i();
    for (int n = r.i(); n; n--)
    {
        int id = r.i();
        glyphs.Add(id, r.get<Glyph>());
    }
    TArray64<uint8> rgba;
    rgba.SetNumUninitialized(dim * dim * 4);
    for (int i = 0; i < dim * dim; i++)
    {
        rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255;
        rgba[i * 4 + 3] = r.p[i];
    }
    atlas = keep(UTexture2D::CreateTransient(dim, dim, PF_B8G8R8A8, NAME_None, rgba));
    atlas->SRGB = true;
    atlas->UpdateResource();
    if (mobile)
    {
        auto mask = [&](bool rim) {
            TArray64<uint8> pixels;
            pixels.SetNumUninitialized(256 * 256 * 4);
            for (int y = 0; y < 256; ++y)
                for (int x = 0; x < 256; ++x)
                {
                    double d = Pt(x - 127.5, y - 127.5).Size();
                    int n = (y * 256 + x) * 4;
                    pixels[n] = pixels[n + 1] = pixels[n + 2] = 255;
                    pixels[n + 3] = uint8(255 * Sat((127.5 - d) / 2) * (rim ? Sat((d - 122.) / 2) : 1));
                }
            auto* t = keep(UTexture2D::CreateTransient(256, 256, PF_B8G8R8A8, NAME_None, pixels));
            t->UpdateResource();
            return t;
        };
        thumbPad = mask(false);
        thumbRim = mask(true);
    }
}
void FDrive::box(double x, double y, double w, double h, Col c)
{
    hud->DrawRect(c, ox + x * scale, oy + y * scale, w * scale, h * scale);
}
void FDrive::line(Pt a, Pt b, Col c, double t)
{
    c.R *= c.A;
    c.G *= c.A;
    c.B *= c.A;
    hud->DrawLine(ox + a.X * scale, oy + a.Y * scale, ox + b.X * scale, oy + b.Y * scale, c, t * scale);
}
double FDrive::label(FString text, double x, double y, double sz, Col c, double align, bool italic)
{
    auto code = [&](TCHAR ch) { return int(ch) + (ch < 127 && italic ? 65536 : 0); };
    double w = 0;
    for (TCHAR ch : text)
        if (auto g = glyphs.Find(code(ch)))
            w += g->advance * sz / 62;
    x -= w * align;
    for (TCHAR ch : text)
        if (auto g = glyphs.Find(code(ch)))
        {
            double b = sz / 62;
            if (ch != ' ')
                hud->DrawTexture(atlas, ox + (x + g->pad * b) * scale, oy + (y - 11 * b) * scale, g->width * b * scale,
                                 90 * b * scale, g->x / 2048., g->y / 2048., g->width / 2048., 90. / 2048., c);
            x += b * g->advance;
        }
    return w;
}
Pt FDrive::eventIcon(int i) const
{
    Pt p = races[i].path[0];
    static const Pt offset[8] = {{-34, 0}, {-36, -6}, {32, 7}, {0, 0}, {-9, 5}, {0, 0}, {0, 0}, {31, -2}};
    return Pt(456, 427) + Pt((p.X + 65) * .476, -(p.Y - 184) * .476) + offset[i];
}
void FDrive::map(bool big)
{
    using namespace Tone;
    Pt mid = big ? Pt(456, 427) : mobile ? padBox(Mini).center : Pt(169, 644);
    double radius = big ? 352 : mobile ? 88 : 109;
    auto rel = [&](Pt p) {
        if (big)
            return mid + Pt((p.X + 65) * .476, -(p.Y - 184) * .476);
        Pt diff = p - s.pos;
        Pt f = Dir(camYaw);
        return mid + Pt((diff | Pt(f.Y, -f.X)), -(diff | f)) * .81;
    };
    auto stripe = [&](Pt a, Pt b, Col col, double width) {
        if (!big)
        {
            Pt d = b - a, n = d.GetSafeNormal(), base = Closest(mid, a, b);
            if ((base - mid).Size() >= radius)
                return;
            double t = (mid - a) | n;
            double ext = sqrt(FMath::Max(0., radius * radius - ((mid - a) - n * t).SizeSquared()));
            b = a + n * FMath::Min(t + ext, d.Size());
            a += n * FMath::Max(0., t - ext);
        }
        line(a, b, col, width);
    };
    if (big)
    {
        box(-hw, -hh, 1440 + 2 * hw, 810 + 2 * hh, fade(ink, .95));
        for (int j = 0; j < 17; j++)
            line({38. + 50 * j, 106}, {38. + 50 * j, 759}, Col(.022f, .034f, .041f));
        for (int j = 0; j < 14; j++)
            line({38, 106. + 50 * j}, {847, 106. + 50 * j}, Col(.022f, .034f, .041f));
        for (auto& h : walls)
            if (h.h > 2 && (h.b - h.a).Size() > 0 && abs(h.a.X + 65) < 839 && abs(h.a.Y - 184) < 649)
                line(rel(h.a), rel(h.b), Col(.041f, .063f, .081f), 2);
        label(TEXT("赛事地图"), 46, 33, 32);
        label(TEXT("GUANGZHOU   /   23° N"), 231, 46, 14, aqua, 0, true);
        label(TEXT("N"), 830, 102, 16, acid);
        line({836, 97}, {836, 68}, acid, 2);
        line({836, 68}, {830, 79}, acid, 2);
        label(TEXT("珠 江"), 382, 91, 19, Col(.24f, .47f, .66f));
        label(TEXT("西  区"), 151, 341, 15, mute);
        label(TEXT("东  区"), 637, 340, 15, mute);
        label(TEXT("南门"), 455, 742, 14, mute);
        label(TEXT("怀士堂"), 424, 404, 15, mute);
        label(TEXT("北门"), 450, 125, 14, mute);
    }
    else
    {
        int ring = mobile ? 94 : 116;
        for (int j = -ring; j <= ring; j += 2)
        {
            double x = sqrt(ring * ring - j * j);
            box(mid.X - x, mid.Y + j, x * 2, 2.1, fade(ink, .78));
        }
        for (int i = 0; i < 76; i++)
            line(mid + Dir(i * 2 * PI / 76) * (ring - 2), mid + Dir((i + 1) * 2 * PI / 76) * (ring - 2), fade(paper, .53), 1.45);
        Pt no = mid + Dir(PI + camYaw) * (ring - 17);
        label(TEXT("N"), no.X, no.Y - 7, 13, acid, .5);
    }
    for (auto& road : roads)
        stripe(rel(road.a), rel(road.b), big ? Col(.27f, .34f, .42f) : fade(paper, .84), big ? 2.3 : 4.3);
    auto& a = races[choice];
    if (big || racing)
    {
        for (int i = 1; i < a.path.Num(); i++)
            stripe(rel(a.path[i - 1]), rel(a.path[i]), i < s.gate && racing ? mute : aqua, 4);
    }
    else if (route.Num())
    {
        Pt prev = s.pos;
        for (auto p : route)
        {
            stripe(rel(prev), rel(p), aqua, 3.4);
            prev = p;
        }
    }
    for (int i = 0; i < races.Num(); i++)
    {
        Pt p = rel(races[i].path[0]);
        if (!big && (p - mid).Size() > radius)
            continue;
        if (big)
        {
            Pt icon = eventIcon(i);
            if (p != icon)
                line(p, icon, i == choice ? acid : aqua, 1.35);
            p = icon;
        }
        double w = big ? (i == choice ? 15 : 11) : 6;
        box(p.X - w - 2, p.Y - w - 2, 2 * w + 4, 2 * w + 4, ink);
        box(p.X - w, p.Y - w, 2 * w, 2 * w, i == choice ? acid : aqua);
        if (big)
            label(FString::FromInt(i + 1), p.X, p.Y - 8, 16, ink, .5, true);
    }
    Pt p = rel(s.pos), forward = big ? Pt(sin(s.yaw), -cos(s.yaw)) : Pt(0, -1), l(-forward.Y, forward.X);
    for (int j : {-1, 1})
    {
        line(p - forward * 7 + l * j * 7, p + forward * 10, ink, 8);
        line(p - forward * 7 + l * j * 7, p + forward * 10, paper, 4);
    }
    if (big)
    {
        box(880, -hh, 560 + hw, 810 + 2 * hh, ink);
        label(TEXT("选择路线"), 918, 60, 28);
        label(TEXT("Horizon    /    08"), 1374, 69, 15, aqua, 1, true);
        label(FString::Printf(TEXT("等级  %02d      %d XP      %d CR"), xp / 2500 + 1, xp, credits), 918, 115, 17,
              mute);
        int count = 0;
        for (int i = 0; i < races.Num(); i++)
            count += (medals >> i) & 1;
        label(FString::Printf(TEXT("达标  %d / 8"), count), 1373, 115, 17, acid, 1);
        for (int i = 0; i < races.Num(); i++)
        {
            bool sel = i == choice;
            double y = 182 + i * 55;
            box(909, y, 469, 49, sel ? acid : Col(.021f, .035f, .054f));
            Col c = sel ? ink : paper;
            label(FString::Printf(TEXT("%02d"), i + 1), 927, y + 14, 19, sel ? ink : aqua, 0, true);
            label(races[i].name, 976, y + 12, 21, c);
            if (medals & (1 << i))
            {
                line({1074, y + 24}, {1079, y + 30}, sel ? ink : acid, 3);
                line({1079, y + 30}, {1090, y + 17}, sel ? ink : acid, 3);
            }
            label(races[i].kind, 1187, y + 15, 16, sel ? ink : mute, .5);
            label(FString::Printf(TEXT("%.2f km"), races[i].length / 1000), 1362, y + 15, 16, c, 1);
        }
        label(FString(TEXT("目标  ")) + Tone::time(a.goal) + TEXT("       最快  ") +
                  (best[choice] ? Tone::time(best[choice]) : TEXT("--:--.--")),
              918, 632, 18, mute);
        if (!racing)
        {
            box(909, 670, 201, 59, paper);
            box(1120, 670, 258, 59, acid);
            label(mobile ? TEXT("导航") : pad ? TEXT("A   导航") : TEXT("ENTER   导航"), 1010, 687, 20, ink, .5);
            label(mobile ? TEXT("直接参赛") : pad ? TEXT("X   直接参赛") : TEXT("F   直接参赛"), 1249, 687, 20, ink, .5);
        }
        else
            label(mobile ? TEXT("赛事进行中    点击继续驾驶") : TEXT("赛事进行中    M 继续驾驶"), 918, 688, 21, aqua);
        label(mobile ? TEXT("<   返回驾驶") : TEXT("M   返回驾驶"), 47, mobile ? 739 : 760, mobile ? 24 : 16, mute);
        label(FString::Printf(TEXT("南门测速  %.0f KM/H     东园漂移  %.0f"), trap, slideBest), 854, 760, 16, mute, 1);
    }
}
void FDrive::draw()
{
    using namespace Tone;
    double width = hud->Canvas->ClipX, heightPx = hud->Canvas->ClipY;
    scale = FMath::Min(width / 1440., heightPx / 810.);
    if (scale < .001)
        return;
    ox = (width - 1440 * scale) * .5;
    oy = (heightPx - 810 * scale) * .5;
    hw = ox / scale;
    hh = oy / scale;
    if(mobile)
    {
        const UCanvas* cv=hud->Canvas;
        FIntPoint minimum=cv->SceneView ? cv->SceneView->UnscaledViewRect.Min : FIntPoint::ZeroValue;
        // UCanvas applies this translation after the player view transform.
        layoutTouch(Pt(FMath::Max(minimum.X+int(cv->OrgX),cv->SafeZonePadX),
                       FMath::Max(minimum.Y+int(cv->OrgY),cv->SafeZonePadY)),width,heightPx);
        if(calibrate>=0)
        {
            box(-hw,-hh,width/scale,heightPx/scale,ink);
            label(TEXT("触控校准"),720,319,40,paper,.5);
            label(FString::Printf(TEXT("依次点击亮色圆心    %d / 4"),calibrate+1),720,393,26,acid,.5);
            label(TEXT("系统返回键取消"),720,455,19,mute,.5);
            for(int i=0;i<4;i++)
            {
                Pt p=target(i);Col c=i==calibrate?acid:i<calibrate?aqua:glass;
                hud->DrawTexture(thumbRim,ox+(p.X-43)*scale,oy+(p.Y-43)*scale,86*scale,86*scale,0,0,1,1,c);
                hud->DrawTexture(thumbPad,ox+(p.X-10)*scale,oy+(p.Y-10)*scale,20*scale,20*scale,0,0,1,1,c);
            }
            return;
        }
    }
    auto gradient = [&](double x, double y, double w, double h, bool horizontal, double strength) {
        for (int i = 0; i < 96; i++)
        {
            double t = i / 96.;
            Col col = fade(ink, strength * (1 - t) * (1 - t) * (1 + 1.94 * t));
            if (horizontal)
                box(x + w * t, y, w / 96, h, col);
            else
                box(x, y + h * t, w, h / 96, col);
        }
    };
    auto keycap = [&](double x, double y, FString k, FString name) {
        double span = FMath::Max(26., k.Len() * 10. + 14);
        box(x, y, span, 25, paper);
        label(k, x + span / 2, y + 4, 15, ink, .5);
        label(name, x + span + 10, y + 2, 17, paper);
        return span;
    };
    auto emblem = [&](double x, double y) {
        for (int i = 0; i < 3; i++)
        {
            Pt a(x + i * 14, y);
            line(a + Pt(0, 32), a + Pt(14, 0), i == 0 ? aqua : acid, 9);
        }
    };
    if (veil > 0 && groundReady < 1)
    {
        box(-hw, -hh, width / scale, heightPx / scale, ink);
        emblem(616, 348);
        label(TEXT("Horizon"), 682, 345, 33, paper, 0, true);
        box(467, 416, 506, 5, glass);
        box(467, 416, 506 * groundReady, 5, acid);
        label(screen == Showroom ? TEXT("正在进入车库") : races[choice].name, 720, 452, 18, aqua, .5);
        return;
    }
    if (screen == Atlas)
    {
        map(true);
        return;
    }
    if (screen == Showroom)
    {
        gradient(-hw, -hh, 845 + hw, 810 + 2 * hh, true, .99);
        gradient(-hw, -hh, width / scale, 134 + hh, false, .52);
        gradient(-hw, 810 + hh, width / scale, -157 - hh, false, .87);
        emblem(79, 57);
        label(TEXT("Horizon"), 143, 52, 34, paper, 0, true);
        label(TEXT("中山大学   /   南校园"), 145, 93, 15, fade(paper, .87));
        label(TEXT("GUANGZHOU     /     23° 06' N"), 1366, 63, 15, paper, 1, true);
        box(75, 151, 5, 25, acid);
        label(car ? TEXT("BMW") : TEXT("TESLA"), 95, 150, 25, acid, 0, true);
        label(car ? TEXT("M4 GT4") : TEXT("ROADSTER"), 70, 189, 73, paper, 0, true);
        label(car ? TEXT("赛道版   /   后轮驱动   /   直列六缸") : TEXT("概念版   /   全轮驱动   /   双模式飞行"), 79,
              278, 18, paper);
        box(75, 329, 410, 57, menu == 0 ? acid : glass);
        Col c = menu == 0 ? ink : paper;
        label(TEXT("<"), 97, 342, 25, c);
        label(TEXT(">"), 461, 342, 25, c, 1);
        label(car ? TEXT("02    /    宝马 M4 GT4 EVO") : TEXT("01    /    特斯拉 Roadster"), 278, 345, 20, c, .5);
        label(TEXT("车身颜色"), 76, 410, 18, menu == 1 ? acid : paper);
        const TCHAR* names[] = {TEXT("朱砂红"), TEXT("霜白"),   TEXT("深海蓝"), TEXT("孔雀绿"),
                                TEXT("日光金"), TEXT("曜石黑"), TEXT("木棉紫")};
        label(wrap == 3 ? TEXT("GT4 原厂配色") : names[paint], 481, 410, 17, paper, 1);
        for (int i = 0; i < 7; i++)
        {
            double x = 77 + i * 59;
            if (i == paint && wrap != 3)
                box(x - 3, 442, 53, 40, menu == 1 ? acid : paper);
            box(x, 445, 47, 34, ink);
            box(x + 2, 447, 43, 30, Paints[i]);
        }
        label(TEXT("车身涂装"), 76, 503, 18, menu == 2 ? acid : paper);
        for (int i = 0; i < (car ? 4 : 3); i++)
        {
            bool active = i == wrap;
            double x = 75 + i * (car ? 104 : 139);
            box(x, 536, car ? 98 : 132, 44, active ? (menu == 2 ? acid : paper) : glass);
            label(i == 0   ? TEXT("纯色")
                  : i == 1 ? TEXT("双条纹")
                  : i == 2 ? TEXT("荧光切线")
                           : TEXT("GT4 原厂"),
                  x + (car ? 49 : 66), 547, car ? 16 : 18, active ? ink : paper, .5);
        }
        label(mobile ? TEXT("点击选择    滑动车身环视") : TEXT("W / S  选择项目     A / D  切换     Z / X  环视"), 76, 607, 17, paper);
        box(75, 659, 410, 65, acid);
        label(TEXT("驶入校园"), 101, 675, 26, ink);
        label(mobile ? TEXT(">>") : pad ? TEXT("A   >") : TEXT("ENTER    >"), 456, 680, 18, ink, 1, true);
        if (mobile)
        {
            label(TEXT("赛事地图    >"), 78, 744, 22, aqua);
            label(TEXT("触控校准"), 481, 745, 20, paper,1);
            box(1092,622,276,64,fade(ink,.83));
            box(1092,622,5,64,aqua);
            label(TEXT("南草坪    /    V45     >"),1230,642,22,aqua,.5);
            if(notify>0)label(message,720,745,20,acid,.5);
        }
        else keycap(75, 751, TEXT("M"), TEXT("赛事地图"));
        label(FString::Printf(TEXT("LV  %02d    /    %d CR"), xp / 2500 + 1, credits), 1367, 750, 19, paper, 1, true);
        label(TEXT("Horizon    /    自由驾驶"), 1367, 713, 18, acid, 1);
        return;
    }
    if (screen == Photo)
    {
        if (!hide && !FScreenshotRequest::IsScreenshotRequested())
        {
            gradient(-hw, 810 + hh, width / scale, -128 - hh, false, .79);
            if (mobile)
            {
                label(landmark?TEXT("<    返回车库"):TEXT("<    返回"), 87, 724, 26);
                label(TEXT("拉远           拉近"), 720, 724, 25, paper, .5);
                label(landmark?TEXT("驶入南草坪附近"):TEXT("保存照片"), 1340, 724, 26, acid, 1);
                if(landmark)
                {
                    for(int i=0;i<3;++i)
                    {
                        box(65+i*131,52,122,56,i==monumentView?acid:glass);
                        label(i==0?TEXT("全景"):i==1?TEXT("铜像"):TEXT("双旗"),126+i*131,67,23,i==monumentView?ink:paper,.5);
                    }
                    if(!settled45)label(TEXT("正在载入南草坪"),1366,71,17,paper,1);
                }
            }
            else label(TEXT("拍照模式     A / D  环绕      W / S  高度      Q / E  远近      H  隐藏界面      ENTER  保存   "
                       "   P  返回"),
                  720, 748, 19, paper, .5);
        }
        return;
    }
    if (screen == Break)
    {
        box(-hw, -hh, width / scale, heightPx / scale, fade(ink, .66));
        box(421, 88, 598, 641, ink);
        emblem(463, 132);
        label(TEXT("暂停"), 534, 128, 34);
        label(FString::Printf(TEXT("%d CR"), credits), 965, 140, 19, acid, 1, true);
        const TCHAR* weatherNames[] = {TEXT("随机交替"), TEXT("晴朗"), TEXT("阴天"), TEXT("阵雨")};
        const TCHAR* gears[] = {TEXT("自动"), TEXT("手动"), TEXT("手动含离合")};
        FString names[] = {
            TEXT("继续驾驶"),
            TEXT("赛事地图"),
            TEXT("返回车库"),
            FString(TEXT("变速箱       ")) + gears[trans],
            guide ? TEXT("驾驶路线    开") : TEXT("驾驶路线    关"),
            FString(TEXT("天气            ")) + weatherNames[weatherLock],
            FString::Printf(TEXT("性能升级    %d / 3                                  1500 CR"), upgrades),
            TEXT("保存并退出")};
        for (int i = 0; i < 8; i++)
        {
            double y = 207 + i * 52;
            box(450, y, 540, 47, i == menu ? acid : Col(.018f, .031f, .05f));
            label(names[i], 475, y + 12, 20, i == menu ? ink : paper);
        }
        if (mobile)
        {
            label(economy ? TEXT("画质  流畅") : TEXT("画质  高清"), 470, 645, 20, aqua);
            label(FString::Printf(TEXT("电台  %d"), station), 685, 645, 20);
            label(muted ? TEXT("开启声音") : TEXT("静音"), 868, 645, 20);
            if (notify > 0) label(message, 470, 688, 16, acid);
        }
        else
        {
            label(TEXT("W / S  选择      ENTER  确认       ESC  返回"), 470, 642, 17, mute);
            label(notify > 0 ? message : TEXT("F8  静音      - / =  电台      T  回到道路"), 470, 681, 16, aqua);
        }
        return;
    }
    if (screen == Podium)
    {
        gradient(-hw, -hh, 1050 + hw, 810 + 2 * hh, true, .99);
        label(races[choice].name, 86, 175, 32, aqua);
        label(won ? TEXT("挑战成功") : TEXT("完成比赛"), 83, 229, 62, paper);
        label(Tone::time(s.elapsed), 79, 333, 73, acid, 0, true);
        label(FString(TEXT("个人最佳   ")) + Tone::time(best[choice]) + TEXT("       目标   ") +
                  Tone::time(races[choice].goal),
              88, 441, 19);
        label(won ? TEXT("+ 1,000 XP      + 2,500 CR") : TEXT("+ 400 XP      + 950 CR"), 88, 495, 24, aqua, 0, true);
        if (mobile)
        {
            label(TEXT("再来一场"), 90, 630, 26, acid);
            label(TEXT("下一站"), 305, 630, 26);
            label(TEXT("漫游"), 467, 630, 26);
            return;
        }
        keycap(90, 628, TEXT("ENTER"), TEXT("再来一场"));
        keycap(300, 628, TEXT("M"), TEXT("下一站"));
        keycap(463, 628, TEXT("ESC"), TEXT("漫游"));
        return;
    }
    if (wet > .04)
    {
        FRandomStream drops(1139);
        for (int j = 0; j < 435 * wet; j++)
        {
            double r = drops.FRand();
            double y = fmod(clock * (475 + r * 870) + drops.FRand() * (heightPx / scale), heightPx / scale) - hh;
            double x = fmod(drops.FRand() * (width / scale) + clock * 52, width / scale) - hw;
            Pt v((x - 720) * .0012 * abs(s.speed) + 3, 9 + r * 21);
            line(Pt(x, y) - v, Pt(x, y), fade(Col(.73f, .85f, 1), wet * (.12 + r * .32)), .5 + r * .7);
        }
    }
    if (s.boost || s.flight > 0 || rewinding)
    {
        FRandomStream streak(34);
        for (int i = 0; i < 76; i++)
        {
            Pt d = Dir(streak.FRand() * PI * 2);
            Pt pt = Pt(720, 363) + Pt(d.X * 890, d.Y * 530) * (.68 + fmod(clock * 1.9 + streak.FRand(), .6));
            line(pt, pt + d * (45 + streak.FRand() * 98), fade(rewinding ? acid : aqua, .26), 1.1);
        }
    }
    gradient(-hw, -hh, width / scale, 138 + hh, false, .71);
    gradient(-hw, 810 + hh, width / scale, -203 - hh, false, .64);
    map(false);
    auto& a = races[choice];
    if (racing)
    {
        box(51, 42, 5, 73, acid);
        label(a.name, 74, 39, 25, paper);
        label(FString::Printf(TEXT("检查点    %02d / %02d"), s.gate, a.path.Num() - 1), 75, 82, 19, aqua);
        label(Tone::time(s.elapsed), 1379, 32, 37, paper, 1, true);
        label(FString(TEXT("目标    ")) + Tone::time(a.goal), 1377, 81, 17, acid, 1);
        if (choice == 2)
            label(s.gate > 19 ? TEXT("圈数  2 / 2") : TEXT("圈数  1 / 2"), 229, 46, 18, acid);
        double dist = (s.pos - a.path[s.gate]).Size();
        double where = FMath::Clamp(a.lengths[s.gate] - dist, a.lengths[s.gate - 1], a.lengths[s.gate]);
        box(460, 40, 520, 5, fade(paper, .41));
        box(460, 40, 520 * where / a.length, 5, aqua);
        if (start <= 0)
        {
            double gap = where - a.progress(s.elapsed);
            label(abs(gap) < .51
                      ? FString(TEXT("并驾齐驱"))
                      : FString::Printf(TEXT("%s    %.0f m"), gap >= 0 ? TEXT("领先") : TEXT("落后"), abs(gap)),
                  1377, 112, 17, gap >= 0 ? aqua : paper, 1);
        }
        bool missed = ((s.pos - a.path[s.gate]) | (a.path[s.gate] - a.path[s.gate - 1])) > 0 && dist > 6;
        FString text = missed ? (mobile ? TEXT("漏旗    倒转 / 重置") : TEXT("漏旗    R 倒转 / T 重置")) : FString::Printf(TEXT("下一检查点   %.0f m"), dist);
        box(579, 61, 282, 37, glass);
        label(text, 720, 68, 19, missed ? red : paper, .5);
        if (!missed && guide && start <= 0)
        {
            for (int k = s.gate; k + 1 < a.path.Num(); k++)
            {
                double ahead = dist + a.lengths[k] - a.lengths[s.gate];
                if (ahead > FMath::Max(58., s.speed * s.speed * .056 + 24.))
                    break;
                double bend = Turn(Angle(a.path[k + 1] - a.path[k]) - Angle(a.path[k] - a.path[k - 1]));
                if (abs(bend) < .36)
                    continue;
                bool slow = s.speed > 8. + 6. / abs(bend) && ahead < s.speed * s.speed * .045 + 9.;
                box(51, 134, 214, 41, slow ? acid : glass);
                label(FString::Printf(TEXT("%s   %.0f m    %s"), bend > 0 ? TEXT("右转") : TEXT("左转"), ahead,
                                      slow ? TEXT("减速") : TEXT("")),
                      68, 143, 19, slow ? ink : paper);
                break;
            }
        }
        if (start > 0)
        {
            box(646, 259, 148, 137, glass);
            label(FString::FromInt(FMath::Min(3, FMath::CeilToInt(start))), 716, 265, 113, acid, .5, true);
        }
    }
    else
    {
        emblem(55, 47);
        label(TEXT("南校园"), 121, 38, 28);
        label(TEXT("FREE DRIVE"), 122, 77, 15, acid, 0, true);
        const TCHAR* weatherText[] = {TEXT("晴朗"), TEXT("阴天"), TEXT("阵雨")};
        label(FString::Printf(TEXT("广州    /    %s"), weatherText[weather]), 1378, 43, 19, paper, 1);
        label(station == 0   ? TEXT("RADIO  OFF")
              : station == 1 ? TEXT("01    /    RACING GAME MENU")
                             : TEXT("02    /    DARKNESS ROAD"),
              1378, 78, 14, aqua, 1, true);
        for (auto& race : races)
            if ((s.pos - race.path[0]).Size() < 13)
            {
                box(529, 139, 382, 60, glass);
                box(529, 139, 5, 60, acid);
                label(race.name, 553, 153, 24, paper);
                label(mobile ? TEXT("点击参赛") : pad ? TEXT("VIEW   参赛") : TEXT("ENTER   参赛"), 887, 159, 17, acid, 1);
            }
        if (route.Num())
        {
            box(551, 53, 338, 43, glass);
            label(a.name + FString::Printf(TEXT("    %.0f m"), (a.path[0] - s.pos).Size()), 720, 63, 20, aqua, .5);
        }
    }
    if (rewinding)
    {
        box(604, 229, 232, 47, glass);
        label(TEXT("<<    时光倒转"), 720, 240, 22, aqua, .5);
    }
    else if (s.skill > 1)
    {
        box(587, 114, 266, 49, glass);
        label(FString::Printf(TEXT("%s   %.0f  x %.1f"), s.air > 0 ? TEXT("腾空") : TEXT("漂移"), s.skill, 1 + s.chain),
              720, 125, 23, acid, .5);
    }
    else if (notify > 0)
    {
        box(482, 212, 476, 41, glass);
        label(message, 720, 221, 19, acid, .5);
    }
    if (mobile)
    {
        touchHUD();
        return;
    }
    if (!racing && timer < 14)
    {
        box(378, 733, 658, 43, glass);
        label(pad ? TEXT("RT  加速     LT  制动      A  手刹      Y  倒转      VIEW  地图")
                  : TEXT("W  加速     S  制动     A / D  转向     空格  手刹     R  倒转     M  地图     ESC  菜单"),
              707, 744, 16, paper, .5);
    }
    Col active = s.boost ? aqua : paper;
    double speed = abs(s.speed) * 3.6;
    label(FString::Printf(TEXT("%03d"), int(speed)), 1324, 592, 86, fade(ink, .68), 1, true);
    label(FString::Printf(TEXT("%03d"), int(speed)), 1321, 589, 86, active, 1, true);
    label(TEXT("KM/H"), 1378, 646, 17, paper, 1, true);
    box(1333, 602, 40, 34, acid);
    label(s.gear == 0 ? TEXT("R") : FString::FromInt(s.gear), 1353, 605, 24, ink, .5, true);
    for (int j = 0; j < 30; j++)
    {
        double x = 1138 + j * 8;
        line({x, 691}, {x + 5, 678}, j < rpm * 30 ? (j > 24 ? red : paper) : fade(paper, .34), 5);
    }
    box(1136, 709, 243, 8, fade(ink, .8));
    box(1136, 709, 243 * Sat(s.n2 / 100), 8, aqua);
    label(FString::Printf(TEXT("N   氮气   %03d%%"), int(s.n2)), 1136, 730, 17, aqua);
    label(s.n2 >= 99.99 && !car ? TEXT("F   飞行")
          : s.clean >= 10       ? TEXT("完美充能")
                                : FString::Printf(TEXT("平稳  %02d / 10"), int(s.clean)),
          1378, 730, 16, paper, 1);
    if (s.drifting)
        label(TEXT("漂移充能"), 1377, 550, 22, acid, 1);
}

void FDrive::touchHUD()
{
    using namespace Tone;
    auto disc = [&](Pt p, double r, Col fill, Col border, double thickness) {
        double x = ox + (p.X - r) * scale, y = oy + (p.Y - r) * scale, size = r * 2 * scale;
        hud->DrawTexture(thumbPad, x, y, size, size, 0, 0, 1, 1, fill);
        hud->DrawTexture(thumbRim, x, y, size, size, 0, 0, 1, 1, border);
        if (thickness > 4)
            hud->DrawTexture(thumbRim, x + 3, y + 3, size - 6, size - 6, 0, 0, 1, 1, border);
    };
    const Pt hub=padBox(Wheel).center;
    const double r=padBox(Wheel).x;
    const bool engaged=steeringFinger>=0;
    const double a=wheelAngle;
    auto radial=[&](double t){return Pt(sin(t),-cos(t));};
    disc(hub,r,fade(ink,engaged?.52:.34),fade(paper,.73),2);
    disc(hub,r-13,fade(ink,.23),fade(paper,.36),2);
    // Fixed graduations and three rotating spokes share one measured angle.
    for(int i=-7;i<=7;i++)
    {
        Pt dir=radial(i*lockAngle/7);
        line(hub+dir*(r-17),hub+dir*(r-6),i==0?acid:fade(paper,.64),i%3?2:3.4);
    }
    for(int i=0;i<3;i++)
    {
        Pt dir=radial(a+(i==0?-1.39:i==1?1.39:PI));
        line(hub+dir*24,hub+dir*(r-15),fade(ink,.93),19);
        line(hub+dir*34,hub+dir*(r-18),fade(paper,.65),5);
    }
    line(hub+radial(a)*(r-29),hub+radial(a)*(r-2),acid,10);
    disc(hub,47,fade(ink,.95),engaged?acid:fade(paper,.86),2);
    for(int i=-1;i<2;i++)
    {
        Pt u=radial(a+.42),v=radial(a+PI*.5);
        line(hub+v*(i*12)-u*14,hub+v*(i*12)+u*14,i<0?aqua:acid,6);
    }
    if(engaged)
    {
        Pt spot=touches[steeringFinger].last;
        disc(spot,21,fade(acid,.24),acid,3);
    }
    auto pedal=[&](Pad id,const TCHAR* title,bool active,Col c){
        Area area=padBox(id);
        disc(area.center,area.x,active?fade(c,.94):fade(ink,.63),c,active?6:3);
        label(title,area.center.X,area.center.Y-15,area.x>80?31:25,active?ink:c,.5);
    };
    pedal(Gas,TEXT("油门"),touch.gas||touch.boost,acid);
    pedal(Brake,TEXT("刹车"),touch.slow,paper);
    pedal(Boost,TEXT("氮气"),touch.boost,aqua);
    if(!car)
    {
        pedal(Special,TEXT("飞行"),s.flight>0,s.n2>=99.99||s.flight>0?aqua:mute);
        pedal(Drift,TEXT("手刹"),touch.drift,paper);
    }
    else pedal(Special,TEXT("手刹"),touch.drift,paper);
    auto key=[&](Pad id,const TCHAR* text,bool on=false){
        Area b=padBox(id);Pt p=b.center;
        box(p.X-b.x,p.Y-b.y,b.x*2,b.y*2,on?aqua:fade(ink,.73));
        label(text,p.X,p.Y-13,23,on?ink:paper,.5);
    };
    key(Pause,TEXT("暂停"));key(View,TEXT("视角"));key(Reset,TEXT("重置"));
    key(Shoot,TEXT("拍照"));key(Horn,TEXT("喇叭"),touch.horn);key(Rewind,TEXT("倒转"),touch.rewind);
    label(TEXT("赛事地图"),padBox(Mini).center.X,414,20,paper,.5);
    if(trans)
    {
        key(Up,TEXT("升挡"));key(Down,TEXT("降挡"));
        if(trans==2)key(Clutch,TEXT("离合"),touch.clutch);
    }
    box(563, 647, 314, 141, fade(ink, .69));
    label(FString::Printf(TEXT("%03d"), int(abs(s.speed) * 3.6)), 737, 651, 65, s.boost ? aqua : paper, 1, true);
    label(TEXT("KM/H"), 752, 687, 18, paper, 0, true);
    box(811, 669, 40, 38, acid);
    label(s.gear ? FString::FromInt(s.gear) : TEXT("R"), 831, 674, 24, ink, .5, true);
    box(586, 725, 268, 9, fade(paper, .24));
    box(586, 725, 268 * Sat(s.n2 / 100), 9, aqua);
    label(FString::Printf(TEXT("N2   %d%%"), int(s.n2)), 586, 746, 20, aqua, 0, true);
    label(s.drifting ? TEXT("漂移充能") : s.n2 >= 99.99 ? TEXT("氮气已满") :
          s.clean >= 10 ? TEXT("完美充能") : FString::Printf(TEXT("平稳  %02d / 10"), int(s.clean)), 854, 746, 18, paper, 1);
}
