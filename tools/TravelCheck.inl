// Include from RambleCheck.inl. Run only with -RambleProbe -TravelProbe.
// Input stays in the game. No desktop input, real player saves or film devices.
static void CheckTravel(FRubyJourney& J,float Delta)
{
    using E=FRubyJourney::EMode;
    using Point=FRubyJourney::FPoint;
    if (J.bTesting || J.bShutdown || !FParse::Param(FCommandLine::Get(),TEXT("RambleProbe")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("TravelProbe"))) return;
    static const FString Dir=FPaths::ProjectSavedDir()/TEXT("RubyTests/Travel");
    static const FString Log=Dir/TEXT("run.tsv");
    static const FString Result=Dir/TEXT("result.txt");
    static int32 Step=0,Frames=0;
    static double Time=0.,Wait=0.,Km=0.;
    static FString Last;
    constexpr int32 Bedroom=45,UpperRoom=1786,Doorway=292,Stop=33;
    const Point FreeGround{0.,100.25,0},FreeUpper{24.,-230.25,1};
    constexpr auto UTF=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
    if (!Frames)
    {
        IFileManager::Get().MakeDirectory(*Dir,true);
        FFileHelper::SaveStringToFile(TEXT("RUNNING"),*Result,UTF);
        FFileHelper::SaveStringToFile(TEXT("step\tframe\ttime\tx\tz\tfloor\tkm\tseen\tfirst_person\tenglish\tevent\n"),*Log,UTF);
    }
    ++Frames;Time+=Delta;
    const auto& Pose=J.Nav.State();
    auto Report=[&](const FString& Text)
    {
        const FString Row=FString::Printf(TEXT("%d\t%d\t%.3f\t%.5f\t%.5f\t%d\t%.9f\t%d\t%d\t%d\t%s\n"),
            Step,Frames,Time,Pose.At.X,Pose.At.Z,Pose.At.Level,Pose.DistanceKm,J.Seen.Num(),
            int32(J.Pref.bFirstPerson),int32(RubyLex::English()),*Text);
        FFileHelper::SaveStringToFile(Row,*Log,UTF,&IFileManager::Get(),FILEWRITE_Append);
    };
    auto Finish=[&](bool Pass,const FString& Text)
    {
        const FString Line=(Pass?FString(TEXT("PASS\t")):FString(TEXT("FAIL\t")))+Text;
        Report(Line);
        const bool Written=FFileHelper::SaveStringToFile(Line,*Result,UTF);
        J.bShutdown=true;
        FPlatformMisc::RequestExitWithStatus(false,Pass && Written?0:5);
    };
    const auto Fail=[&](const FString& Text){Finish(false,Text);};
    if (!FPaths::IsSamePath(J.Cabinet.Folder,FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RubyTests/Ramble"))) ||
        !J.Cabinet.LegacyFolder.IsEmpty() || J.Cabinet.Route!=INDEX_NONE || J.Cabinet.bReadOnly)
    {Fail(TEXT("expected isolated writable Ramble profile"));return;}
    if (!J.bStarted || J.Tale.Active() || !J.Company || J.Company->Player.IsValid() || J.Company->Voice || !J.Company->Veil)
    {Fail(TEXT("expected the standalone garden"));return;}
    if (Time>125.) {Fail(TEXT("timed out"));return;}
    if (J.Mode==E::Loading || !J.PhotoFile.IsEmpty()) return;
    if (!Last.IsEmpty())
    {
        if (IFileManager::Get().FileSize(*Last)<1024) {Fail(TEXT("missing screenshot ")+Last);return;}
        Last.Reset();
    }
    Wait+=Delta;
    if (Wait<(Step==0?1.5:.62)) return;
    auto Next=[&](const FString& Text){Report(Text);Wait=0.;++Step;};
    auto Photo=[&](const TCHAR* Stem)
    {
        Last=Dir/(FString(Stem)+TEXT(".png"));
        J.RequestPhoto(Last,true);
        if (J.PhotoFile!=Last) {Fail(TEXT("screenshot request rejected ")+Last);return;}
        Next(Stem);
    };
    auto OnMap=[&](){return J.Mode==E::Atlas && J.Atlas.IsOpen();};
    auto Same=[&](Point P)
    {
        return Pose.At.Level==P.Level && FMath::Abs(Pose.At.X-P.X)<.00001 && FMath::Abs(Pose.At.Z-P.Z)<.00001 &&
               FMath::Abs(Pose.DistanceKm-Km)<.0000001;
    };
    auto Jump=[&](Point P,const TCHAR* Event)
    {
        if (!OnMap() || !J.Atlas.HandleKey(EKeys::T) || J.Mode!=E::Loading || J.Atlas.IsOpen() ||
            !J.bWaitSave || !J.bDirty || !Same(P) || J.Nav.HasRoute() || J.Nav.Following() ||
            !J.Nav.Stops().empty() || !J.TourName.IsEmpty() || J.PC.Doors->IsSeated() || Pose.Moved!=0.)
        {Fail(TEXT("T failed to transfer cleanly at ")+FString(Event));return;}
        Next(Event);
    };
    auto Arrived=[&](int32 Id,Point P,bool FirstPerson)
    {
        if (J.Mode!=E::Walk || !Same(P) || !J.Nav.Walkable(Pose.At) || J.PC.Doors->Blocking(Pose.At)>=0 ||
            J.PC.Doors->PanelBetween(Pose.At,Pose.At,.19) || J.Pref.bFirstPerson!=FirstPerson ||
            J.Nav.HasRoute() || J.bWaitSave || J.bDirty || J.Nav.Following()) return false;
        if (FirstPerson && (J.Company->bVisible || J.ChaseCm!=0. ||
            !J.PC.Eye->GetActorLocation().Equals(J.PC.Doors->EyeCm(Pose),.01))) return false;
        if (!FirstPerson && (J.ChaseCm<0. || J.Company->bVisible!=(J.ChaseCm>49.))) return false;
        FRubyEntry Saved;
        if (!J.Cabinet.Read(0,Saved) || J.Cabinet.bUsedBackup || J.Cabinet.bUsedTemporary ||
            Saved.At.Level!=P.Level || FMath::Abs(Saved.At.X-P.X)>.00001 || FMath::Abs(Saved.At.Z-P.Z)>.00001 ||
            FMath::Abs(Saved.Km-Km)>.0000001 || Saved.bHasMark || !Saved.Tour.IsEmpty() || !Saved.Seat.IsEmpty()) return false;
        return Id==INDEX_NONE || (J.Know(Id) && Saved.Visited.Contains(J.Key(Id)));
    };
    switch(Step)
    {
    case 0:
        if (J.Sites.Num()!=3348 || J.PlaceCount!=1292 || J.NumFast!=171 ||
            J.Sites[Bedroom].bFast || !J.Sites[Stop].bFast || !J.Sites[UpperRoom].bIndoor ||
            J.Sites[UpperRoom].Point.Level!=1)
        {Fail(TEXT("unexpected location catalogue"));return;}
        // Repeated probes also begin with no visits other than the entrance.
        J.Pref.bFirstPerson=false;J.Pref.bEnglish=false;J.Pref.bHud=true;
        J.Enter();Next(TEXT("fresh isolated walk"));return;
    case 1:
        if (J.Mode!=E::Walk || RubyLex::English() || J.Know(Bedroom) || J.Know(UpperRoom) ||
            J.CanTravel(Bedroom,J.Sites[Bedroom].Point))
        {Fail(TEXT("initial visit or outside-map guard"));return;}
        J.Press(EKeys::M);Next(TEXT("M"));return;
    case 2:
    {
        if (!OnMap()) {Fail(TEXT("M did not open the map"));return;}
        int32 Upper=0;
        for (int32 I=0;I<J.Sites.Num();++I)
        {
            const auto P=J.Sites[I].Point;
            if (!J.Atlas.CanTeleport(I,P)) {Fail(TEXT("locked site ")+J.Key(I));return;}
            if (P.Level==1) ++Upper;
        }
        if (Upper!=182 || J.Atlas.FindText(TEXT("黛玉臥房"))!=Bedroom ||
            J.Atlas.FindText(TEXT("Daiyu's Bedroom"))!=Bedroom || J.Atlas.FindText(TEXT("zzzz-no-such-room-98241"))!=INDEX_NONE ||
            !J.Atlas.HandleKey(EKeys::T) || !OnMap())
        {Fail(TEXT("first-visit catalogue, bilingual search or stale search result"));return;}
        J.Map(0);
        if (!J.Atlas.HandleKey(EKeys::F) || J.Mode!=E::Walk || !J.Nav.Following())
        {Fail(TEXT("F follow"));return;}
        Next(TEXT("3348 available, 182 upstairs, zh/en search, no result blocks T, F follows"));return;
    }
    case 3:
        if (J.Nav.HasRoute()) return;
        Km=Pose.DistanceKm;
        if (Km<.004 || Km>.008) {Fail(TEXT("expected actual walking distance before transfer"));return;}
        J.Map(Bedroom);
        if (!J.Atlas.HandleKey(EKeys::Enter) || J.Mode!=E::Walk || !J.Nav.HasRoute() ||
            J.Nav.Following() || J.Nav.Target().Id!=Bedroom)
        {Fail(TEXT("Enter guide"));return;}
        J.Press(EKeys::M);Next(TEXT("Enter guide and reopen M with route selected"));return;
    case 4:
        if (!OnMap() || J.Know(Bedroom) || !J.Atlas.HandleKey(EKeys::Slash) ||
            J.Atlas.HandleKey(EKeys::T) || !OnMap() || !J.Atlas.HandleKey(EKeys::Escape) || !OnMap())
        {Fail(TEXT("T must not trigger while typing"));return;}
        Photo(TEXT("01-zh-map"));return;
    case 5:
        Jump(J.Sites[Bedroom].Point,TEXT("T first visit at ordinary landmark"));return;
    case 6:
        if (!Arrived(Bedroom,J.Sites[Bedroom].Point,false) || !J.bInside || J.Room<J.PlaceCount)
        {Fail(TEXT("ground-floor interior, third person or autosave"));return;}
        Photo(TEXT("02-zh-bedroom"));return;
    case 7:
        J.Press(EKeys::V);J.Press(EKeys::L);J.Map(UpperRoom);
        Next(TEXT("V L and upper room"));return;
    case 8:
        if (!OnMap() || J.Know(UpperRoom) || !J.Pref.bFirstPerson || !RubyLex::English())
        {Fail(TEXT("English upper-floor map"));return;}
        Photo(TEXT("03-en-upper-map"));return;
    case 9:
        Jump(J.Sites[UpperRoom].Point,TEXT("T first visit to upper room"));return;
    case 10:
        if (!Arrived(UpperRoom,J.Sites[UpperRoom].Point,true) || !J.bInside || J.Room!=UpperRoom)
        {Fail(TEXT("upstairs, first-person eye or autosave"));return;}
        Photo(TEXT("04-en-upper-room"));return;
    case 11:
        J.Enter(0);Next(TEXT("reload isolated autosave"));return;
    case 12:
    {
        if (!Arrived(UpperRoom,J.Sites[UpperRoom].Point,true) || !J.Know(Bedroom) || J.Room!=UpperRoom)
        {Fail(TEXT("restored location, km or visits"));return;}
        J.Map(Doorway);
        const auto Before=J.Nav.Revision();
        if (!OnMap() || J.Travel(INDEX_NONE,J.Sites[Doorway].Point) || J.Travel(J.Sites.Num(),FreeGround) ||
            J.Travel(-2,FreeGround) || J.Travel(Stop,FreeGround) || J.Travel(INDEX_NONE,{0.,100.,2}) ||
            J.Travel(INDEX_NONE,{-8100.,100.,0}) || J.Nav.Revision()!=Before || !Same(J.Sites[UpperRoom].Point) ||
            J.Atlas.SelectPoint({0.,100.,1}) || !J.Atlas.HandleKey(EKeys::T) || !OnMap())
        {Fail(TEXT("invalid selection changed player or retained old target"));return;}
        J.Map(Doorway);Jump(J.Sites[Doorway].Point,TEXT("invalid picks rejected, named doorway safe"));return;
    }
    case 13:
        if (!Arrived(Doorway,J.Sites[Doorway].Point,true) || J.Know(Stop))
        {Fail(TEXT("doorway clearance or unvisited stop"));return;}
        J.Map(Stop);Jump(J.Sites[Stop].Point,TEXT("T to unvisited diamond"));return;
    case 14:
        if (!Arrived(Stop,J.Sites[Stop].Point,true)) {Fail(TEXT("diamond arrival"));return;}
        J.Press(EKeys::M);
        if (!OnMap() || !J.Atlas.SelectPoint(FreeUpper)) {Fail(TEXT("upper free point"));return;}
        Jump(FreeUpper,TEXT("free upper-floor pick"));return;
    case 15:
        if (!Arrived(INDEX_NONE,FreeUpper,true) || !J.bInside) {Fail(TEXT("free upper arrival"));return;}
        J.Press(EKeys::V);J.Press(EKeys::L);J.Press(EKeys::M);
        if (!OnMap() || !J.Atlas.SelectPoint(FreeGround)) {Fail(TEXT("ground free point"));return;}
        Next(TEXT("V L and free ground point"));return;
    case 16:
        Photo(TEXT("05-zh-free-map"));return;
    case 17:
        Jump(FreeGround,TEXT("free ground pick"));return;
    case 18:
        if (!Arrived(INDEX_NONE,FreeGround,false) || !J.Company->bVisible || RubyLex::English() ||
            !J.Know(Bedroom) || !J.Know(UpperRoom) || !J.Know(Doorway) || !J.Know(Stop))
        {Fail(TEXT("third-person return, prior visits or km"));return;}
        Photo(TEXT("06-zh-ground"));return;
    case 19:
        J.Press(EKeys::T);Next(TEXT("T in walk"));return;
    default:
        if (J.Mode!=E::Folio || J.Page!=FRubyFolio::EPage::Options)
        {Fail(TEXT("T outside the map no longer opens settings"));return;}
        Finish(true,TEXT("3348 available / first visits / rooms on both floors / stop / doorway / free points / reject bad picks / F / Enter / typing / km / autosave and reload / eye and chase / zh and en / settings"));
        return;
    }
}
