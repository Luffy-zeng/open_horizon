void FDrive::trailFX()
{
    FProcMeshSection shadow, marks, smoke;
    auto disk = [&](FProcMeshSection& out, V3 origin, V3 forward, V3 right, int sides) {
        for (int j = 0; j < sides; j++)
        {
            auto p = [&](int n) {
                double angle = 2 * PI * n / sides;
                return origin + forward * cos(angle) + right * sin(angle);
            };
            quad(out, origin, p(j), p(j + 1), origin);
        }
    };
    Pt f = Dir(s.yaw), l(f.Y, -f.X);
    double z = height(s.pos);
    V3 front = W(f, (height(s.pos + f) - height(s.pos - f)) * .5);
    V3 side = W(l, (height(s.pos + l) - height(s.pos - l)) * .5);
    V3 center = W(s.pos, z + .034);
    for (int i = 0; i < 9; i++)
    {
        double r = i * .054;
        if (s.air < .2 || i < 2)
            disk(shadow, center, front * (2.05 + r), side * (.79 + r), 24);
    }
    if (s.air < .22)
        for (int j : {-1, 1})
            for (int k : {-1, 1})
            {
                V3 p = center + front * (j * 1.46) + side * (k * .81);
                for (int i = 0; i < 5; i++)
                    disk(shadow, p, front * (.27 + i * .055), side * (.14 + i * .034), 12);
            }
    if (screen == Open && start == 0 && !rewinding)
    {
        bool skidding = s.air < .06 && (s.drifting || (hand && abs(s.speed) > 4) || (wet > .48 && s.speed > 11.));
        if (skidding && (rubber.IsEmpty() || (rubber.Last().p - (s.pos - f * 1.44)).Size() > .31))
            rubber.Add({s.pos - f * 1.44, l, clock});
        while (rubber.Num() && (rubber.Num() > 165 || clock - rubber[0].birth > 6))
            rubber.RemoveAt(0, 1, EAllowShrinking::No);
    }
    for (int i = 1; i < rubber.Num(); i++)
    {
        auto& a = rubber[i - 1];
        auto& b = rubber[i];
        if (b.birth - a.birth > .15 || (b.p - a.p).Size() > 2)
            continue;
        for (int dir : {-1, 1})
        {
            auto point = [&](const Trail& t, double d) {
                Pt p = t.p + t.side * d * dir;
                return W(p, height(p) + .03);
            };
            if (wet < .48)
                quad(marks, point(a, .7), point(a, .92), point(b, .92), point(b, .7));
            double age = clock - b.birth;
            if (age < .76 && age >= 0)
            {
                Pt p = b.p + b.side * dir * (.82 + age * .82);
                double rad = (.17 + age * .74) * 100;
                V3 origin = W(p, height(p) + .16 + age * (.58 + .2 * sin(b.birth * 64)));
                disk(smoke, origin, cam->GetActorRightVector() * rad, cam->GetActorUpVector() * rad * .75, 9);
            }
        }
    }
    trails->SetProcMeshSection(0, shadow);
    trails->SetProcMeshSection(1, marks);
    trails->SetProcMeshSection(2, smoke);
}
