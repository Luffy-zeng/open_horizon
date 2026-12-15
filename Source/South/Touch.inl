// Coordinates are in the same safe 1440 x 810 frame as the garage.
// Hands move outward on ultrawide screens. Fingers own a control until release.
void FDrive::graphics(bool low)
{
    economy = low;
    refresh45=true;
    sun->SetDynamicShadowCascades(low ? 1 : 2);
    sun->SetDynamicShadowDistanceMovableLight(low ? 4300 : 7800);
    pc->ConsoleCommand(low ? TEXT("r.Shadow.MaxResolution 512") : TEXT("r.Shadow.MaxResolution 1536"));
    pc->ConsoleCommand(low ? TEXT("r.ScreenPercentage 75") : TEXT("r.ScreenPercentage 100"));
    pc->ConsoleCommand(TEXT("t.MaxFPS 60"));
    if (!test)
    {
        GConfig->SetBool(TEXT("South"), TEXT("Economy"), low, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
}


FDrive::Area FDrive::padBox(Pad id) const
{
    const double e = hw*.80;
    switch(id)
    {
    case Wheel:   return {{194-e,621},136,136};
    case Gas:     return {{1298+e,647},96,96};
    case Brake:   return {{1104+e,674},75,75};
    case Boost:   return {{1150+e,503},65,65};
    case Special: return {{1323+e,461},60,60};
    case Drift:   return {{959+e,579},57,57};
    case Mini:    return {{114-e,309},94,94};
    case Race:    return {{720,169},191,30};
    default:
        if(id>=Up && id<=Clutch) return {{416-e,500.+104*(id-Up)},56,32};
        return {{1090.+e+124*((id-Pause)%3),201.+85*((id-Pause)/3)},56,32};
    }
}
void FDrive::resetFingers()
{
    for(auto& c: touches) c={};
    steeringFinger=-1;
    wheelAngle=0;
    touch={};
    taps.Reset();
}
void FDrive::layoutTouch(Pt corner,double w,double h)
{
    touchOrigin=corner;
    FString key=FString::Printf(TEXT("Panel_%d_%d_%d_%d"),int(w),int(h),int(corner.X),int(corner.Y));
    if(key==touchProfile) return;
    resetFingers();
    touchProfile=key;
    calibrate=-1;
    touchGain=Pt(1,1);bias=Pt::ZeroVector;
    FString entry;
    if(!test && GConfig->GetString(TEXT("South.Touch"),*key,entry,GGameUserSettingsIni))
    {
        TArray<FString> f;
        if(entry.ParseIntoArray(f,TEXT(","))==4)
        {
            touchGain=Pt(FCString::Atod(*f[0]),FCString::Atod(*f[1]));
            bias=Pt(FCString::Atod(*f[2]),FCString::Atod(*f[3]));
        }
    }
    tracing=FParse::Param(FCommandLine::Get(),TEXT("SouthTrace"));
    UE_LOG(LogTemp,Display,TEXT("PANEL %s scale %.5f layout %.2f %.2f"), *key,scale,ox,oy);
}
Pt FDrive::target(int i) const
{
    return Pt((i==1||i==2) ? 1330+hw*.75 : 110-hw*.75, i<2?95:715);
}
void FDrive::calibrateAt(Pt pos)
{
    tapMarks[calibrate++]=pos;
    if(calibrate!=4)return;
    Pt span = (tapMarks[2]-tapMarks[0]+Pt(tapMarks[1].X-tapMarks[3].X,tapMarks[3].Y-tapMarks[1].Y))*.5;
    Pt reference = (target(2)-target(0))*scale;
    Pt offset = touchOrigin+Pt(ox,oy);
    bool ok = span.X > reference.X*.55 && span.Y > reference.Y*.55 && span.X < reference.X*1.65 && span.Y < reference.Y*1.65;
    if(ok)
    {
        Pt g=reference/span;
        Pt b=offset+Pt(720,405)*scale-(tapMarks[0]+tapMarks[1]+tapMarks[2]+tapMarks[3])*.25*g;
        for(int i=0;i<4;i++)
            ok &= (tapMarks[i]*g+b-offset-target(i)*scale).Size() < 30*scale;
        if(ok)
        {
            touchGain=g; bias=b;
            GConfig->SetString(TEXT("South.Touch"),*touchProfile,*FString::Printf(TEXT("%.8f,%.8f,%.4f,%.4f"),g.X,g.Y,b.X,b.Y),GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
    }
    calibrate=-1;
    toast(ok?TEXT("触控校准已保存"):TEXT("触点不一致，请重新校准"));
}
void FDrive::readTouches()
{
    touch={};
    bool sampled[10]={};
    if(calibrate>=0 && pc->WasInputKeyJustPressed(EKeys::Android_Back))calibrate=-1;
    for(const auto& e:taps)
    {
        Pt p=hudPoint(e.pos);
        bool begin=e.phase==ETouchType::Began, held=e.phase!=ETouchType::Ended;
        if(tracing && (begin || !held))
            UE_LOG(LogTemp,Display,TEXT("PAD %d %d v=%.1f,%.1f hud=%.1f,%.1f screen=%d"),e.id,int(e.phase),e.pos.X,e.pos.Y,p.X,p.Y,int(screen));
        if(calibrate>=0)
        {
            if(begin)calibrateAt(e.pos);
            continue;
        }
        if(!begin && !touches[e.id].held)continue;
        if(begin){feedback=.17;feedbackPos=p;}
        finger(e.id,p,held,begin);
        sampled[e.id]=true;
    }
    taps.Reset();
    for(int i=0;i<10;++i)
        if(!sampled[i] && touches[i].held)
            finger(i,touches[i].last,true,false);
    if(steeringFinger<0)touch.steer=0;
    if(tracing && steeringFinger>=0)
        UE_LOG(LogTemp,Display,TEXT("WHEEL angle=%.2f steer=%.3f gas=%d"),wheelAngle*Deg,touch.steer,int(touch.gas));
}
void FDrive::finger(int id, Pt p, bool held, bool tapped)
{
    Contact& c=touches[id];
    const bool began=tapped || (held && !c.held);
    if(!held || began)
    {
        if(steeringFinger==id){steeringFinger=-1;wheelAngle=0;touch.steer=0;}
        c={};
        if(!held && !began)return;
        c.origin=screen;c.first=c.last=p;
    }
    c.held=held;
    if(c.origin!=screen)return;
    Pt move=p-c.last;
    c.last=p;
    const double x=c.first.X,y=c.first.Y;
    if(began && screen!=Open){touch.tap=true;touch.point=p;}
    if(screen==Showroom)
    {
        if(began && y>=730 && y<=790 && x>=356 && x<=529)
        {
            calibrate=0;
            c.held=false;
            touch.tap=false;
        }
        if(x>530)orbit+=move.X*.008;
        touch.map|=began && y>730 && y<=790 && x>=64 && x<295;
    }
    if(screen==Break && began && y>=628 && y<682)
    {
        if(x>=450 && x<640)graphics(!economy);
        touch.music|=x>=650 && x<820;
        touch.mute|=x>=826 && x<=990;
    }
    if(screen==Photo)
    {
        if(y<682)
        {
            orbit+=move.X*.007;
            if(move.Y!=0)tilt=FMath::Clamp(tilt+move.Y*.004,landmark?-.04:.035,landmark?.92:1.48);
        }
        else
        {
            touch.pause|=began && x>=58 && x<265;
            if(x>=540 && x<900)zoom=FMath::Clamp(zoom+(x<720?1:-1)*world->GetDeltaSeconds()*(landmark?12.:6.),3.4,28.);
            touch.race|=began && x>(landmark?1110:1140) && x<1390;
        }
    }
    if(screen==Atlas)
        touch.pause|=began && ((x>=26 && x<280 && y>715 && y<794) || (racing && x>907 && x<1380 && y>650 && y<745));
    if(screen!=Open)return;
    auto onPad=[&](Pad key){return padBox(key).hit(c.first);};
    auto roundHit=[&](Pad key){return padBox(key).round(c.first,9);};
    if(roundHit(Wheel))
    {
        if(began && steeringFinger<0)
        {
            steeringFinger=id;
            c.ring=(p-padBox(Wheel).center).Size()>=62;
        }
        if(id!=steeringFinger)return;
        const Pt d=p-padBox(Wheel).center;
        if(c.ring)
        {
            // Clockwise on the display steers right. Use wrapped angular deltas,
            // including when the contact travels from 179 degrees to -179.
            double a=atan2(d.Y,d.X);
            bool valid=d.Size()>38;
            if(valid && c.validAngle)
                wheelAngle=FMath::Clamp(wheelAngle+Turn(a-c.angle),-lockAngle,lockAngle);
            c.angle=a;
            c.validAngle=valid;
        }
        else wheelAngle=FMath::Clamp((p.X-x)/107.,-1.,1.)*lockAngle;
        double q=wheelAngle/lockAngle;
        touch.steer=FMath::Sign(q)*pow(Sat((abs(q)-.019)/.981),1.13);
    }
    else if(roundHit(Gas))touch.gas=true;
    else if(roundHit(Brake))touch.slow=true;
    else if(roundHit(Boost))touch.boost=true;
    else if(roundHit(Special)){if(car)touch.drift=true;else touch.hitFlight|=began;}
    else if(!car && roundHit(Drift))touch.drift=true;
    else if(roundHit(Mini) || (abs(x-padBox(Mini).center.X)<90 && y>398 && y<449))touch.map|=began;
    else if(onPad(Pause))touch.pause|=began;
    else if(onPad(View))touch.camera|=began;
    else if(onPad(Reset))touch.reset|=began;
    else if(onPad(Shoot))touch.snap|=began;
    else if(onPad(Horn))touch.horn|=began;
    else if(onPad(Rewind))touch.rewind=true;
    else if(trans && onPad(Up))touch.up|=began;
    else if(trans && onPad(Down))touch.down|=began;
    else if(trans==2 && onPad(Clutch))touch.clutch=true;
    else if(!racing && onPad(Race))touch.race|=began;
    else touch.glance=FMath::Clamp((p.X-x)*.009,-3.14,3.14);
}
