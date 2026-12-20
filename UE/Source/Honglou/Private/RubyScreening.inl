// Exercise the actual player bindings. Direct action calls cannot detect missing hardware mappings.
bool BoundFilmKey(FRubyJourney& J,const FKey K)
{
    auto* In=J.PC.FindComponentByClass<UInputComponent>();
    if(!In)return false;
    for(const FInputKeyBinding& Binding:In->KeyBindings)
    {
        if(Binding.KeyEvent==IE_Pressed && Binding.Chord.Key==K && Binding.KeyDelegate.IsBound())
        {
            Binding.KeyDelegate.Execute(K);
            Log(FString::Printf(TEXT("INPUT\t%s"),*K.ToString()));
            return true;
        }
    }
    return false;
}
double PreviousProgress=0.,PreviousPosition=0.;
int32 PreviousStep=INDEX_NONE;
TSet<FString> StartedFX;
TSet<FString> FinishedCues;
void Screening(FRubyJourney& J,float Dt)
{
    auto& T=J.Tale;
    if(!State)
    {
        if(First>=T.Chapters[0].Count-1){Finish(J,false,TEXT("insufficient remaining scenes"));return;}
        J.StartDrama(0,First);Timer=0.;Wait=0;State=1;
        return;
    }
    if(State==1)
    {
        if(!J.DramaUI() || !T.bNear || T.Phase || T.Step!=First)
        {Finish(J,false,TEXT("cannot reach opening"));return;}
        J.ScriptKey(EKeys::Enter);Timer=0.;State=2;
        return;
    }
    Timer+=Dt;
    if(Timer>157. || !J.Company || J.Company->bError)
    {Finish(J,false,TEXT("screening timeout ")+Active);return;}
    if(J.Mode==JourneyMode::Loading)return;
    if(J.DramaUI())
    {
        const bool bFinal=T.Beat().Ch==1 && T.Step==T.Chapters[0].Count-1 && T.Phase==1 && !J.bChapterPlay;
        const bool bSeen=Good==T.Chapters[0].Count-First && Notes==(First<=9?1:0);
        const bool bEvents=StartedFX.Num()==FinishedCues.Num();
        Finish(J,bFinal && bSeen && bEvents,FString::Printf(TEXT("chapter=%d scenes=%d answers=%d effects=%d/%d"),T.Beat().Ch,Good,Notes,StartedFX.Num(),FinishedCues.Num()));
        return;
    }
    if(J.Mode!=JourneyMode::Film || J.Company->bVisible)
    {Finish(J,false,TEXT("unexpected mode ")+Active);return;}
    if(!J.Company->bReady || !J.Company->Screen())return;
    if(!Wait && J.FilmClock>.38)
    {
        if(!BoundFilmKey(J,EKeys::C) || !J.bChapterPlay)
        {Finish(J,false,TEXT("cannot start chapter"));return;}
        Wait=1;
    }
    if(J.Company->Current!=Active)
    {
        if(!Active.IsEmpty() && PreviousProgress<.91 && PreviousStep!=T.Step)
        {Finish(J,false,TEXT("ended early ")+Active);return;}
        if(PreviousStep!=T.Step)PreviousProgress=0.;
        PreviousPosition=0.;PreviousStep=T.Step;Active=J.Company->Current;
        if(J.bBranch)++Notes;else ++Good;
        if(!T.bNear || T.Phase || T.Beat().Ch!=1 || T.Step!=First+Good-1 || T.Route!=0 ||
            !J.Company->Programme.Contains(Active) || Active!=J.RollName(J.bBranch))
        {Finish(J,false,TEXT("unexpected shot ")+Active);return;}
        const auto Timing=J.Company->Programme.FindChecked(Active);
        if(FMath::Abs(double(Timing.Frames)/24.-J.FilmLength)>.078)
        {Finish(J,false,TEXT("runtime ")+Active);return;}
        if(Timing.FirstSample>=0)FinishedCues.Add(Active);
        Log(FString::Printf(TEXT("PLAY\t%s\t%d\t%.3f\t%s"),*Active,T.Step,J.FilmLength,*J.Label(T.Beat().Site)));
        Timer=0.;
    }
    if(J.Company->bEffectStarted)StartedFX.Add(Active);
    const double P=J.Company->Fraction();
    if(PreviousProgress>P+.011 || PreviousPosition>J.FilmClock+.024 || P<0. || P>1.001)
    {Finish(J,false,TEXT("time moved backwards ")+Active);return;}
    PreviousProgress=P;PreviousPosition=J.FilmClock;
}
