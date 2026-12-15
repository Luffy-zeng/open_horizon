// Geometry from sysu-south-v0.45.0-preview, keyed to survey metres. The base
// cells stay drivable while a second archive streams fine masonry and planting.
void FDrive::initRelief()
{
    static_assert(sizeof(Block45)==56);
    auto raw=Bytes(TEXT("Relief45.idx"));
    Reader r{raw.GetData()};
    const int version=r.i(),count=r.i();
    check(version==45 && raw.Num()==8+int(sizeof(Block45))*count);
    blocks.SetNumUninitialized(count);
    FMemory::Memcpy(blocks.GetData(),r.p,count*sizeof(Block45));
    const auto& tail=blocks.Last();
    int64 expected=tail.offset+tail.n*16+tail.indices*2, allBytes=0;
    for(int j=0;allBytes<expected;++j)
    {
        TUniquePtr<FArchive> file(IFileManager::Get().CreateFileReader(*ContentFile(FString::Printf(TEXT("Detail45_%02d.bin"),j))));
        check(file && file->TotalSize()==FMath::Min<int64>(1LL<<26,expected-allBytes));
        allBytes+=file->TotalSize();
        reliefArchives.Add(MoveTemp(file));
    }
    TMap<FString,int> last;
    int total=0;
    for(int i=0;i<count;++i)
    {
        const auto& b=blocks[i];
        check(b.mat>=57 && b.mat<=63 && b.n<65536 && b.offset+b.n*16+b.indices*2<=allBytes);
        FString group=FString::Printf(TEXT("%d,%d/%d,%d"),int(b.x),int(b.y),b.mat,int(b.reach));
        int* prior=last.Find(group);
        if(!prior || clusters[*prior].verts+b.n>65000)
        {
            int id=clusters.AddDefaulted();
            auto& c=clusters[id];
            c.center=Pt(b.x,b.y); c.range=b.reach;c.materialIndex=b.mat;
            prior=&last.Add(group,id);
        }
        auto& c=clusters[*prior];
        c.verts+=b.n;c.indices+=b.indices;c.pages.Add(i);total+=b.indices/3;
    }
    for(int i=57;i<64;++i)
    {
        if(i==58||i==59)
        {
            shaders[i]=material(TEXT("Silk45"));
            shaders[i]->SetTextureParameterValue(TEXT("Albedo"),LoadObject<UTexture2D>(nullptr,
                *FString::Printf(TEXT("/Game/Art/T%d.T%d"),i,i)));
        }
        else
        {
            auto* m=shaders[i]=material(TEXT("Heritage45"));
            m->SetScalarParameterValue(TEXT("Bronze"),i==57?1.f:0.f);
            m->SetScalarParameterValue(TEXT("Metal"),i==57?.64f:.018f);
            m->SetScalarParameterValue(TEXT("Rough"),i==57?.46f:i==63?.18f:i==62?.94f:.72f);
            m->SetScalarParameterValue(TEXT("Sheen"),i==57?.105f:i==63?.26f:0.f);
            m->SetScalarParameterValue(TEXT("Foliage"),i==62?1.f:0.f);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("V45 930ad4a %d triangles in %d pages / %d clusters"),total,count,clusters.Num());
}
FProcMeshSection FDrive::decode45(int id)
{
    const auto& c=clusters[id];
    FProcMeshSection part;
    auto& vertices=part.ProcVertexBuffer;
    auto& indices=part.ProcIndexBuffer;
    vertices.Reserve(c.verts);indices.Reserve(c.indices);
    struct Sample {uint16 pos[3];uint8 u,v;FFloat16 tx,ty;uint8 r,g,b,a;};
    static_assert(sizeof(Sample)==16);
    TArray<uint8> bytes;
    for(int idx:c.pages)
    {
        const auto& b=blocks[idx];
        bytes.SetNumUninitialized(b.n*16+b.indices*2,EAllowShrinking::No);
        int copied=0;
        while(copied<bytes.Num())
        {
            const int64 global=b.offset+copied;
            auto& ar=reliefArchives[int(global>>26)];
            int64 localPos=global & ((1LL<<26)-1);
            int cnt=FMath::Min<int>(bytes.Num()-copied,int(ar->TotalSize()-localPos));
            check(cnt>0);
            ar->Seek(localPos);
            ar->Serialize(bytes.GetData()+copied,cnt);
            copied+=cnt;
        }
        const Sample* pts=reinterpret_cast<const Sample*>(bytes.GetData());
        const uint16* triangles=reinterpret_cast<const uint16*>(pts+b.n);
        int base=vertices.AddUninitialized(b.n);
        for(int j=0;j<b.n;++j)
        {
            const auto& a=pts[j];
            auto& v=*new(&vertices[base+j])FProcMeshVertex;
            v.Position=V3(b.lo[1]+b.extent[1]*a.pos[1]/65535.,b.lo[0]+b.extent[0]*a.pos[0]/65535.,
                          b.lo[2]+b.extent[2]*a.pos[2]/65535.)*100.;
            double x=a.v/127.-1., y=a.u/127.-1., z=1.-abs(x)-abs(y);
            v.Normal=V3(x-FMath::Sign(x)*FMath::Max(-z,0.),y-FMath::Sign(y)*FMath::Max(-z,0.),z).GetSafeNormal();
            v.Tangent=FProcMeshTangent((v.Normal ^ (abs(z)>.75?V3::RightVector:V3::UpVector)).GetSafeNormal(),false);
            v.Color=FColor(a.r,a.g,a.b,255);
            v.UV0=Pt(float(a.tx),1.-float(a.ty));
            part.SectionLocalBox+=v.Position;
        }
        int begin=indices.AddUninitialized(b.indices);
        for(int j=0;j<b.indices;++j)indices[begin+j]=base+triangles[j];
    }
    return part;
}
void FDrive::detailStream()
{
    const Pt at=landmark?Pt(1,152):s.pos;
    if(refresh45 || (at-previousPlace).SizeSquared()>3.5*3.5)
    {
        refresh45=false;previousPlace=at;settled45=false;
        struct Pick { double priority;int id; };
        TArray<Pick> pool;
        for(int i=0;i<clusters.Num();++i)
        {
            auto& c=clusters[i];
            c.wanted=false;
            double dist2=(at-c.center).SizeSquared();
            const bool hero=c.materialIndex<61;
            double reach=c.range*(economy&&!hero?.67:1.)+(c.live?5.:0.);
            if(dist2>reach*reach)continue;
            double score=dist2/(reach*reach);
            if(hero)score-=4;
            if(c.materialIndex==62)score+=.6;
            if(c.live)score-=.09;
            pool.Add({score,i});
        }
        pool.Sort([](const Pick& a,const Pick& b){return a.priority<b.priority;});
        int left=mobile?(economy?1300000:3650000):6400000;
        reliefQueue.Reset();
        for(const Pick& p:pool)
        {
            auto& c=clusters[p.id];
            if(c.verts>left && c.materialIndex>=61)continue;
            left-=c.verts;
            c.wanted=true;
            if(!c.live)reliefQueue.Add(p.id);
        }
        for(int i=activeClusters.Num()-1;i>=0;--i)
        {
            auto& c=clusters[activeClusters[i]];
            if(!c.wanted)
            {
                c.live->DestroyComponent();
                c.live->ClearAllMeshSections();
                c.live=nullptr;
                activeClusters.RemoveAtSwap(i);
            }
        }
    }
    if(reliefJob.IsValid())
    {
        if(!reliefJob.IsReady())return;
        auto results=reliefJob.Get();
        reliefJob=TFuture<TArray<Ready45>>();
        for(auto& result:results)
        {
            auto& c=clusters[result.id];
            if(c.live || !c.wanted)continue;
            auto* m=comp<Mesh>(anchor,false);
            m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            m->SetCastShadow(c.materialIndex!=62 && c.range>25);
            m->SetProcMeshSection(0,result.mesh);
            m->SetMaterial(0,shaders[c.materialIndex]);
            m->RegisterComponent();
            c.live=m;
            activeClusters.Add(result.id);
        }
    }
    TArray<int> batch;
    int n=0;
    while(!reliefQueue.IsEmpty() && n<40000 && batch.Num()<6)
    {
        const int id=reliefQueue[0];
        reliefQueue.RemoveAt(0,1,EAllowShrinking::No);
        if(clusters[id].live || !clusters[id].wanted)continue;
        batch.Add(id);n+=clusters[id].verts;
    }
    if(!batch.IsEmpty())
    {
        // One serial reader, separate from the 80 m ground stream.
        reliefJob=Async(EAsyncExecution::ThreadPool,[this,batch=MoveTemp(batch)](){
            TArray<Ready45> result;
            for(int id:batch)result.Add(Ready45{id,decode45(id)});
            return result;
        });
    }
    else if(!settled45)
    {
        settled45=true;
        if(landmark||tracing||test)
        {
            int tris=0,flags45=0;
            for(int i:activeClusters){tris+=clusters[i].indices/3;if(clusters[i].materialIndex==58||clusters[i].materialIndex==59)flags45+=clusters[i].indices/3;}
            UE_LOG(LogTemp,Display,TEXT("V45 DRAW %.1f %.1f clusters=%d tris=%d flags=%d"),at.X,at.Y,activeClusters.Num(),tris,flags45);
        }
    }
}
