// Runs with an isolated Cabinet in editor and packaged play. Exercise both
// language routes, physical key bindings, source anchors and cue timing.
int32 SamplesSeen=0;
double Stamp=0.;
FString OpeningKey;
void LanguageCheck(FRubyJourney& J,float Dt)
{
    using Page=FRubyFolio::EPage;
    auto& T=J.Tale;
    auto& V=J.Pref;
    auto& Player=*J.Company;
    if(!J.PhotoFile.IsEmpty())return;
    if(State==2){++Index;Timer=0.;State=0;return;}
    Timer+=Dt;
    if(Timer>18.){Finish(J,false,TEXT("timeout ")+FString::FromInt(Index));return;}
    auto Verify=[&](bool OK,const FString& Item){
        if(!OK){Finish(J,false,FString::Printf(TEXT("step %d / %s"),Index,*Item));return;}
        Active=FString::Printf(TEXT("%02d-"),Index)+Item;State=1;Timer=0.;Frame.Reset();
    };
    auto Speak=[&]()->USoundWaveProcedural*{
        if(!Player.Speech.IsValidIndex(Player.Speaking))return nullptr;
        auto* Component=Player.Speech[Player.Speaking].Cue.IsReader()?Player.ReaderChannel:Player.CastChannel;
        return IsValid(Component)?Cast<USoundWaveProcedural>(Component->GetSound()):nullptr;
    };
    if(State==1)
    {
        if(J.Mode==JourneyMode::Loading)return;
        Frame.Add(Dt);
        if(Timer<Settle || Frame.Count<MinFrames)return;
        if(!Capture(J,Active,true))Finish(J,false,TEXT("camera capture failed ")+Active);
        return;
    }
    switch(Index)
    {
    case 0:
        if(Timer<.4)return;
        Verify(J.Mode==JourneyMode::Front && !V.bEnglish && !T.bEnglish,TEXT("zh-title"));return;
    case 1:
        Verify(J.Folio.HandleKey(EKeys::L) && V.bEnglish && T.bEnglish && V.bEnglishSpeech &&
            V.bEnglishSubs && RubyLex::English() && V.BookLanguage==1,TEXT("en-title"));return;
    case 2:
        J.Shell(Page::Options);Verify(J.Folio.IsOpen(),TEXT("en-options"));return;
    case 3:
        J.Shell(Page::Language);Verify(J.Folio.IsOpen(),TEXT("en-languages"));return;
    case 4:
        Verify(J.Folio.HandleKey(EKeys::L) && !V.bEnglish && !V.bEnglishSpeech && !V.bEnglishSubs && !V.BookLanguage,TEXT("zh-languages"));return;
    case 5:
        if(!J.Folio.HandleKey(EKeys::L)){Finish(J,false,TEXT("L not received"));return;}
        J.Shell(Page::Help);Verify(V.bEnglish && J.Folio.IsOpen(),TEXT("en-controls"));return;
    case 6:
        J.Shell(Page::About);Verify(V.bEnglish && J.Folio.IsOpen(),TEXT("en-credits"));return;
    case 7:
        J.Shell(Page::Tours);Verify(V.bEnglish && J.Folio.TourCount()==9,TEXT("en-tours"));return;
    case 8:
        J.Shell(Page::Front);J.Drama(StoryOp::Index);J.Drama(StoryOp::Cast);
        Verify(J.DramaUI() && T.Select==1,TEXT("en-cast"));return;
    case 9:
        if(!Player.bReady || Player.LastPTS<.6)return;
        Verify(!Player.bMediaSound && Player.Speech.Num()==1 && Player.Speech[0].Cue.Unit==TEXT("P01") &&
            Player.Speech[0].bPlayed && T.Players[1].Name==TEXT("Lin Daiyu"),TEXT("en-cast-reel"));return;
    case 10:
        if(!J.Folio.HandleKey(EKeys::L)){Finish(J,false,TEXT("cast key"));return;}
        Verify(!V.bEnglish && Player.bMediaSound && T.Players[1].Name==TEXT("林黛玉"),TEXT("zh-cast"));return;
    case 11:
        J.Folio.HandleKey(EKeys::L);J.Drama(StoryOp::Chapters);J.Drama(StoryOp::Preview,120);
        Verify(V.bEnglish && T.Pick==120,TEXT("en-chapters"));return;
    case 12:
        J.StartDrama(0,5);OpeningKey=T.Beat().Key;
        Verify(J.Mode==JourneyMode::Loading && T.HasPrelude(),TEXT("en-script"));return;
    case 13:
        Verify(J.ShowSource() && J.Reader.IsOpen(),TEXT("en-novel"));return;
    case 14:
        Verify(J.Reader.HandleKey(EKeys::B) && V.BookLanguage==2,TEXT("both-novel"));return;
    case 15:
        Verify(J.Reader.HandleKey(EKeys::Equals) && J.Reader.HandleKey(EKeys::PageDown),TEXT("both-large"));return;
    case 16:
        Verify(J.Reader.HandleKey(EKeys::B) && V.BookLanguage==0,TEXT("zh-large"));return;
    case 17:
        Verify(J.Reader.HandleKey(EKeys::B) && J.Reader.HandleKey(EKeys::Hyphen) && V.BookLanguage==1 &&
            J.Reader.FindText(TEXT("Crimson Pearl")),TEXT("en-lookup"));return;
    case 18:
        Verify(J.Reader.HandleKey(EKeys::B) && V.BookLanguage==2 && J.Reader.FindText(TEXT("通靈")),TEXT("zh-lookup"));return;
    case 19:
        if(!J.Reader.FindText(TEXT("葬花")) || !J.Reader.FindText(TEXT("𦵏花")) ||
           !J.Reader.FindText(TEXT("絳珠")) || !J.Reader.FindText(TEXT("绛珠")) ||
           !J.Reader.FindText(TEXT("聽了")) || !J.Reader.FindText(TEXT("𦗟了")))
        {Finish(J,false,TEXT("historical forms"));return;}
        J.Reader.HandleKey(EKeys::Escape);
        Verify(J.DramaUI() && T.Beat().Key==OpeningKey && T.Phase==0,TEXT("en-resume"));return;
    case 20:
        J.ScriptKey(EKeys::K);J.Nav.Look(.2,-.35);
        Verify(J.bPlaying() && J.Company->bVisible && T.bNear,TEXT("en-walk"));return;
    case 21:
        Verify(BoundFilmKey(J,EKeys::C) && BoundFilmKey(J,EKeys::X) && !V.bAssistCamera,TEXT("en-manual"));return;
    case 22:
        Verify(BoundFilmKey(J,EKeys::X) && V.bAssistCamera && BoundFilmKey(J,EKeys::MiddleMouseButton),TEXT("en-follow"));return;
    case 23:
        if(FMath::Abs(J.Nav.State().Pitch)>.045){Finish(J,false,TEXT("story camera"));return;}
        Verify(BoundFilmKey(J,EKeys::P) && J.Mode==JourneyMode::Photo,TEXT("photo"));return;
    case 24:
        if(!BoundFilmKey(J,EKeys::P)){Finish(J,false,TEXT("photo return"));return;}
        if(J.Mode!=JourneyMode::Walk || !J.Company->bVisible || V.bFirstPerson)
        {Finish(J,false,TEXT("restore third person"));return;}
        Verify(BoundFilmKey(J,EKeys::V) && V.bFirstPerson && J.Mode==JourneyMode::Walk &&
            !Player.bVisible && J.ChaseCm==0. && J.PC.Eye->GetActorLocation().Equals(J.PC.Doors->EyeCm(J.Nav.State()),.01)
            && T.Beat().Key==OpeningKey,TEXT("en-first-person"));return;
    case 25:
        if(!V.bFirstPerson || Player.bVisible || !BoundFilmKey(J,EKeys::M))
        {Finish(J,false,TEXT("story map from first person"));return;}
        Verify(J.Atlas.IsOpen() && J.Atlas.FindText(TEXT("Mount Yuanmu"))==1069 &&
               J.Atlas.FindText(TEXT("元墓"))==1069 && J.Atlas.FindText(TEXT("沁芳亭"))==22 &&
               J.Atlas.FindText(TEXT("Fragrant Infusion Pavilion"))==22 &&
               J.Atlas.FindText(TEXT("Daiyu's Bedroom"))==45 && J.Atlas.FindText(TEXT("120"))>=0 &&
               J.Atlas.FindText(TEXT("瀟湘館"))==33 && J.Atlas.FindText(TEXT("Bamboo Lodge"))==33,TEXT("en-atlas"));return;
    case 26:
        J.HidePanels();J.DrawTale(StorySheet::Scene);
        if(!J.Folio.HandleKey(EKeys::L)){Finish(J,false,TEXT("L in script"));return;}
        Verify(!T.bEnglish && T.HasPrelude() && T.Beat().Key==OpeningKey && T.Beat().Quote.Len()==T.Beat().Units && V.BookLanguage==2,TEXT("zh-scene"));return;
    case 27:
        J.Folio.HandleKey(EKeys::L);J.ScriptKey(EKeys::K);
        // Exercise the procedural channels while the offscreen application is muted.
        FApp::SetVolumeMultiplier(0.f);
        V.Master=.80;V.Narration=.79;V.Dialogue=.63;
        Verify(V.bEnglish && V.bFirstPerson && !Player.bVisible && J.bPlaying() && T.bNear && T.Beat().Key==OpeningKey,TEXT("en-ready"));return;
    case 28:
        if(Wait==0)
        {
            if(!BoundFilmKey(J,EKeys::E) || J.Mode!=JourneyMode::Film){Finish(J,false,TEXT("E not bound"));return;}
            Wait=1;return;
        }
        if(J.FilmClock<1.1 || !Speak() || J.Lyric().IsEmpty())return;
        SamplesSeen=Speak()->GetAvailableAudioByteCount();
        Stamp=J.FilmClock;
        Verify(!Player.bMediaSound && V.bEnglishSpeech && Player.Speech.Num()==3 && SamplesSeen>0 &&
               J.FilmWho()==TEXT("Narrator"),TEXT("film-en-en"));return;
    case 29:
        if(J.FilmClock<Stamp+.5)return;
        if(!Speak() || Speak()->GetAvailableAudioByteCount()>=SamplesSeen)
        {Finish(J,false,FString::Printf(TEXT("audio bytes remain %d / %d"),Speak()?Speak()->GetAvailableAudioByteCount():0,SamplesSeen));return;}
        Log(FString::Printf(TEXT("AUDIO\tconsumed=%d\telapsed=%.3f"),SamplesSeen-Speak()->GetAvailableAudioByteCount(),J.FilmClock-Stamp));
        Stamp=J.FilmClock;
        Verify(BoundFilmKey(J,EKeys::U) && !V.bEnglishSubs && V.bEnglishSpeech && J.FilmWho()!=TEXT("Narrator") &&
            Player.Speaking==0 && !Player.bMediaSound,TEXT("film-en-zh"));return;
    case 30:
        Verify(BoundFilmKey(J,EKeys::I) && !V.bEnglishSpeech && !V.bEnglishSubs && J.FilmClock>Stamp &&
            !Player.bMediaSound && Speak()!=nullptr,TEXT("film-zh-zh"));return;
    case 31:
        if(!BoundFilmKey(J,EKeys::SpaceBar) || !Player.bPaused){Finish(J,false,TEXT("press pause"));return;}
        Stamp=J.FilmClock;
        Verify(BoundFilmKey(J,EKeys::U) && V.bEnglishSubs && !V.bEnglishSpeech,TEXT("film-zh-en"));return;
    case 32:
        if(!BoundFilmKey(J,EKeys::I) || !V.bEnglishSpeech || !Player.bPaused || Player.Speaking>=0)
        {Finish(J,false,TEXT("voice switch while paused"));return;}
        Verify(FMath::Abs(Stamp-J.FilmClock)<.15 && BoundFilmKey(J,EKeys::SpaceBar) && !Player.bPaused,TEXT("film-return"));return;
    case 33:
        if(J.FilmClock<=Stamp+.45)return;
        Verify(!Player.bMediaSound && Speak() && J.FilmClock>Stamp+.4 && BoundFilmKey(J,EKeys::Enter) &&
            J.DramaUI() && T.Phase==1 && T.Beat().Key==OpeningKey,TEXT("en-after"));return;
    case 34:{
        FRubyCabinet Read;
        if(!Read.Open(J.Cabinet.Folder) || !Read.Settings.bEnglish || !Read.Settings.bEnglishSubs ||
           !Read.Settings.bEnglishSpeech || !Read.Settings.bAssistCamera || !Read.Settings.bFirstPerson || Read.Settings.BookLanguage!=2)
        {Finish(J,false,TEXT("preferences after reopening"));return;}
        if(!J.Save(3) || !J.Folio.HandleKey(EKeys::L) || !J.Load(3) || T.Beat().Key!=OpeningKey || T.Phase!=1)
        {Finish(J,false,TEXT("cross-language save"));return;}
        Verify(!T.bEnglish && V.BookLanguage==2,TEXT("zh-saved"));return;}
    case 35:
        if(!J.ShowSource() || !J.Reader.IsOpen()){Finish(J,false,TEXT("reopened source"));return;}
        J.Reader.Open(120);
        Verify(J.Reader.HandleKey(EKeys::End) && V.BookLanguage==2,TEXT("120-parallel"));return;
    case 36:
        J.Reader.HandleKey(EKeys::Escape);
        Verify(T.Step==5 && T.Phase==1 && J.DramaUI(),TEXT("return-from-120"));return;
    case 37:
        J.ScriptKey(EKeys::K);
        Verify(T.Active() && J.Mode==JourneyMode::Walk && V.bFirstPerson && !Player.bVisible &&
               T.Beat().Key==OpeningKey,TEXT("zh-first-after-film"));return;
    case 38:
        Verify(BoundFilmKey(J,EKeys::V) && !V.bFirstPerson && J.Mode==JourneyMode::Walk &&
               Player.bVisible && T.Beat().Key==OpeningKey && T.Phase==1,TEXT("zh-third-after-film"));return;
    default:
        Finish(J,true,TEXT("language / index / intro / search / parallel reader / V camera before and after film / story M / save / four audio and subtitle combinations / live audio consumption / pause and resume"));
        return;
    }
}

