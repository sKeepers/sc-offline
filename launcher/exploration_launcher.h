// Included by launcher.cpp after Gui; the dialog edits configuration only, never starts the game.
#pragma once
static wstring ReportStamp() {
    SYSTEMTIME t; GetLocalTime(&t);wchar_t s[80];
    swprintf_s(s,L"%04u%02u%02u-%02u%02u%02u-%03u-%lu",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId());return s;
}
static bool FreshReportInput(const wstring& p,ULONGLONG since) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    return GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&a) && FileTimeU64(a.ftLastWriteTime)>=since;
}
static void WriteSessionReport(const wstring& here,const wstring& game,const std::string& build,DWORD exitCode,ULONGLONG since) {
    const wstring dir=here+L"\\data\\sessions"; CreateDirectoryW(dir.c_str(),nullptr);
    const wstring stamp=ReportStamp(), folder=dir+L"\\"+stamp; CreateDirectoryW(folder.c_str(),nullptr);
    std::string report="# Отчёт запуска sc-offline RU — Exploration 1\n\nВерсия игры: "+build+"\n\nКод выхода процесса: "+std::to_string(exitCode)+"\n\n";
    report+="Отчёт фиксирует сообщения мода; доступность функции не доказывает её проверку в игре. Восстановление системных изменений выполняет отдельный помощник; его итог смотрите в лаунчере.\n\n## Диагностика мода\n\n```text\n";
    std::string text;
    if(FreshReportInput(here+L"\\data\\mod.log",since) && ReadAll(here+L"\\data\\mod.log",text)) {
        size_t from=0;
        while(from<text.size()) {const size_t end=text.find('\n',from);auto line=text.substr(from,end==std::string::npos?std::string::npos:end-from);
            if(line.find("[core]")!=std::string::npos || line.find("[exploration]")!=std::string::npos || line.find("[npc]")!=std::string::npos || line.find("[spawn] blocked")!=std::string::npos || line.find("MISSING")!=std::string::npos || line.find("FAILED")!=std::string::npos || line.find("crashed")!=std::string::npos) report+=line+"\n";
            if(end==std::string::npos)break;from=end+1;
        }
        CopyFileW((here+L"\\data\\mod.log").c_str(),(folder+L"\\mod.log").c_str(),FALSE);
    } else report+="Свежий mod.log не найден; старый журнал не использован.\n";
    report+="```\n\n## Доступность функций\n\n```text\n";
    if(FreshReportInput(here+L"\\data\\capabilities-ru.txt",since) && ReadAll(here+L"\\data\\capabilities-ru.txt",text))report+=text;
    else report+="Отчёт возможностей этой сессии не создан: персонаж мог не загрузиться.\n";
    report+="```\n\n## Сбой игры\n\n```text\n";
    if(FreshReportInput(game+L"\\Game.log",since) && ReadAll(game+L"\\Game.log",text)) {
        bool found=false;size_t from=0;
        while(from<text.size()){auto end=text.find('\n',from);auto line=text.substr(from,end==std::string::npos?std::string::npos:end-from);
            if(line.rfind("Exception ",0)==0 || line.rfind("Is GPU crash:",0)==0 || line.rfind("Is out of",0)==0 || line.rfind("Is fatal error:",0)==0 || line.rfind("- Fatal error message:",0)==0){report+=line+"\n";found=true;}
            if(end==std::string::npos)break;from=end+1;
        }
        if(!found)report+="Маркеры исключения не найдены. Это не гарантирует отсутствие сбоя.\n";
    } else report+="Свежий Game.log не найден.\n";
    report+="```\n";
    if(WriteAll(folder+L"\\report.ru.md",report)) {
        WriteAll(dir+L"\\latest.ru.md",report);
        Out("[i] Отчёт запуска: %ls\\report.ru.md\n",folder.c_str());
    }else Out("[!] Не удалось записать отчёт запуска.\n");
}
static void ShowSessionReport() {
    const auto file=g_gui.here+L"\\data\\sessions\\latest.ru.md";
    if(IsFile(file))ShellExecuteW(g_gui.wnd,L"open",L"notepad.exe",(L"\""+file+L"\"").c_str(),nullptr,SW_SHOWNORMAL);
    else AppendOutput(L"\nОтчёт появится после следующего запуска и выхода из игры.\n");
}
static bool SelfTestProfileShipNames();
static int SelfTestExplorationReport(const wstring& fixture) {
    // Explicit fixture directory only: no game lookup, helper, network or user configuration.
    CreateDirectoryW(fixture.c_str(),nullptr);CreateDirectoryW((fixture+L"\\data").c_str(),nullptr);
    if(!WriteAll(fixture+L"\\data\\mod.log","[core] signatures: 70/70 OK\n[exploration] session saved: Daymar\n[npc] spawned 1 x Transport\n[spawn] blocked Transport\n") ||
        !WriteAll(fixture+L"\\data\\capabilities-ru.txt","spawn.ship: доступно\n") ||
        !WriteAll(fixture+L"\\Game.log","private-unrelated-line\nException EXCEPTION_ACCESS_VIOLATION\nIs GPU crash: No\n- Fatal error message: Missing some required components on actor Transport_123\n"))return 1;
    WriteSessionReport(fixture,fixture,"fixture-build",5,0);
    std::string report;if(!ReadAll(fixture+L"\\data\\sessions\\latest.ru.md",report))return 1;
    if(report.find("70/70")==std::string::npos || report.find("spawn.ship")==std::string::npos ||
       report.find("EXCEPTION_ACCESS_VIOLATION")==std::string::npos || report.find("private-unrelated-line")!=std::string::npos ||
       report.find("Missing some required components on actor Transport_123")==std::string::npos ||
       report.find("[npc] spawned 1 x Transport")==std::string::npos || report.find("[spawn] blocked Transport")==std::string::npos)return 1;
    Out("PASS fresh diagnostics and crash markers included; unrelated game lines excluded\n");
    WriteSessionReport(fixture,fixture,"fixture-build",0,~0ull);
    if(!ReadAll(fixture+L"\\data\\sessions\\latest.ru.md",report) || report.find("70/70")!=std::string::npos || report.find("spawn.ship")!=std::string::npos)return 1;
    Out("PASS stale log and capability report excluded\n");
    const auto ini=fixture+L"\\test.ini";
    if(!WriteAll(ini,"# keep comment\nresume = on\nautosave = off\nstart_ship = DRAK_Cutlass_Black\n") || !SetIniValue(ini,"start","Daymar"))return 1;
    Config cfg;ReadConfig(ini,cfg);std::string contents;ReadAll(ini,contents);
    if(!cfg.resume || cfg.autosave || cfg.start!=L"Daymar" || contents.find("# keep comment")==std::string::npos)return 1;
    Out("PASS flight configuration parsed; profile update preserves existing keys and comments\n");
    if(!SelfTestProfileShipNames())return 1;
    Out("PASS readable ship labels resolve to exact classes; partial queries cannot be saved\n");return 0;
}

enum { pfStart=1,pfShip,pfSave,pfCancel,pfAutosave,pfMatches,pfPlayerName,pfSaveName,
       pfSystem,pfPlaceType,pfPlaceSearch,pfPlaceList,pfAlt,pfManufacturer,pfShipType,pfHideAI,pfPlaceInfo };
struct PlaceRow { wstring system,name,type,entity; double x=0,y=0,z=0,arrival=20; };
struct ShipMeta { wstring manufacturer,type,model; };
struct FlightProfileSearch {
    struct Ship { wstring cls,label; };
    std::vector<Ship> ships;
    std::vector<size_t> view;          // rows currently shown in the ship combo
    std::vector<PlaceRow> places;
    std::vector<size_t> placeView;     // rows currently shown in the place list
    std::vector<wstring> systems,placeTypes,manufacturers,shipTypes;
    std::map<wstring,ShipMeta> meta;
    bool updating = false;
};
static wstring ProfileShipLabel(const wstring& cls) {
    const size_t split=cls.find(L'_');
    const wstring prefix=cls.substr(0,split);
    struct Manufacturer { const wchar_t* code;const wchar_t* name; };
    static const Manufacturer manufacturers[]={
        {L"AEGS",L"Aegis"},{L"ANVL",L"Anvil"},{L"ARGO",L"Argo"},
        {L"BANU",L"Banu"},{L"CNOU",L"Consolidated Outland"},
        {L"CRUS",L"Crusader"},{L"DRAK",L"Drake"},{L"ESPR",L"Esperia"},
        {L"GAMA",L"Gatac"},{L"GRIN",L"Greycat"},{L"KRIG",L"Kruger"},
        {L"MISC",L"MISC"},{L"MRAI",L"Mirai"},{L"ORIG",L"Origin"},
        {L"RSI",L"RSI"},{L"TMBL",L"Tumbril"},{L"VNCL",L"Vanduul"},
        {L"XIAN",L"Aopoa"}};
    wstring label=cls;
    for(const auto& m:manufacturers)if(!_wcsicmp(prefix.c_str(),m.code) && split!=wstring::npos) {
        label=wstring(m.name)+L" "+cls.substr(split+1);break;
    }
    size_t variant=wstring::npos;
    for(auto token:{L"_PU_",L"_AI_",L"_Unmanned_",L"_Template",L"_TEMP_"})
        variant=(std::min)(variant,label.find(token));
    if(variant!=wstring::npos)label.replace(variant,1,L" — ");
    // Keep every variant token: two classes must never silently become one choice.
    std::replace(label.begin(),label.end(),L'_',L' ');
    return label;
}
static bool ProfileShipMatches(const wstring& name,const wstring& query) {
    wstring foldedName=name,foldedQuery=query;
    for(auto& c:foldedName)c=(wchar_t)towlower(c);
    for(auto& c:foldedQuery)c=(wchar_t)towlower(c);
    return foldedName.find(foldedQuery)!=wstring::npos;
}
static wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    wstring out(s.size(), L'\0');
    out.resize(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), (int)out.size()));
    return out;
}
static double ProfileDouble(const wstring& text) {
    // The catalog uses '.' regardless of the system locale, so parse it by hand.
    const wstring t=Trim(text);
    size_t i=0; bool neg=false;
    if(i<t.size()&&(t[i]==L'-'||t[i]==L'+')){neg=t[i]==L'-';++i;}
    double v=0; while(i<t.size()&&t[i]>=L'0'&&t[i]<=L'9'){v=v*10+(t[i]-L'0');++i;}
    if(i<t.size()&&t[i]==L'.'){++i;double f=0.1;while(i<t.size()&&t[i]>=L'0'&&t[i]<=L'9'){v+=(t[i]-L'0')*f;f*=0.1;++i;}}
    return neg?-v:v;
}
static int ProfileInt(const wstring& text) { return (int)ProfileDouble(text); }
static std::vector<wstring> ProfileFields(const wstring& line) {
    std::vector<wstring> out; size_t pos=0;
    while(pos<=line.size()) {
        const size_t bar=line.find(L'|',pos);
        out.push_back(Trim(line.substr(pos,bar==wstring::npos?wstring::npos:bar-pos)));
        if(bar==wstring::npos)break;
        pos=bar+1;
    }
    return out;
}
static bool ProfileHasVariant(const wstring& cls) {
    for(auto token:{L"_PU_AI",L"_AI_",L"_Unmanned_",L"_Template",L"_TEMP_"})
        if(cls.find(token)!=wstring::npos)return true;
    return false;
}
static void LoadProfileData(const wstring& here,FlightProfileSearch& search) {
    std::string text;
    if(ReadAll(here+L"\\data\\places.txt",text)) {
        const wstring all=Utf8ToWide(text);
        size_t pos=0;
        while(pos<=all.size()) {
            size_t nl=all.find(L'\n',pos); if(nl==wstring::npos)nl=all.size();
            wstring line=all.substr(pos,nl-pos); pos=nl+1;
            if(!line.empty()&&line.back()==L'\r')line.pop_back();
            if(line.empty()||line[0]==L'#')continue;
            const auto f=ProfileFields(line);
            if(f.size()<8)continue;
            PlaceRow row; row.system=f[0]; row.name=f[1]; row.type=f[2]; row.entity=f[3];
            row.x=ProfileDouble(f[4]); row.y=ProfileDouble(f[5]); row.z=ProfileDouble(f[6]); row.arrival=ProfileDouble(f[7]);
            if(row.name.empty()||row.entity.empty())continue;
            search.places.push_back(row);
        }
    }
    if(ReadAll(here+L"\\data\\ship-meta.txt",text)) {
        const wstring all=Utf8ToWide(text);
        size_t pos=0;
        while(pos<=all.size()) {
            size_t nl=all.find(L'\n',pos); if(nl==wstring::npos)nl=all.size();
            wstring line=all.substr(pos,nl-pos); pos=nl+1;
            if(!line.empty()&&line.back()==L'\r')line.pop_back();
            if(line.empty()||line[0]==L'#')continue;
            const auto f=ProfileFields(line);
            if(f.size()<4)continue;
            search.meta[f[0]]={f[1],f[2],f[3]};
        }
    }
    std::set<wstring> systems,types,manufacturers,shipTypes;
    for(const auto& p:search.places){systems.insert(p.system);types.insert(p.type);}
    for(const auto& kv:search.meta){if(!kv.second.manufacturer.empty())manufacturers.insert(kv.second.manufacturer);if(!kv.second.type.empty())shipTypes.insert(kv.second.type);}
    search.systems.assign(systems.begin(),systems.end());
    search.placeTypes.assign(types.begin(),types.end());
    search.manufacturers.assign(manufacturers.begin(),manufacturers.end());
    search.shipTypes.assign(shipTypes.begin(),shipTypes.end());
    std::string ships;
    if(ReadAll(here+L"\\data\\ships.txt",ships)) {
        const wstring all=Utf8ToWide(ships);
        size_t pos=0;
        while(pos<=all.size()) {
            size_t nl=all.find(L'\n',pos); if(nl==wstring::npos)nl=all.size();
            wstring line=all.substr(pos,nl-pos); pos=nl+1;
            if(!line.empty()&&line.back()==L'\r')line.pop_back();
            if(line.empty()||line[0]==L'#')continue;
            search.ships.push_back({line,ProfileShipLabel(line)});
        }
    }
}
static void AddComboItems(HWND combo,const std::vector<wstring>& items,const wchar_t* all) {
    SendMessageW(combo,CB_RESETCONTENT,0,0);
    SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)all);
    for(const auto& item:items)SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)item.c_str());
    SendMessageW(combo,CB_SETCURSEL,0,0);
}
static void UpdatePlaceInfo(HWND wnd,FlightProfileSearch& search) {
    const int index=(int)SendMessageW(GetDlgItem(wnd,pfPlaceList),LB_GETCURSEL,0,0);
    if(index<0||(size_t)index>=search.placeView.size()) {
        SetWindowTextW(GetDlgItem(wnd,pfPlaceInfo),L"Точка не выбрана.");
        return;
    }
    const PlaceRow& row=search.places[search.placeView[index]];
    wchar_t line[640];
    if(_wcsicmp(row.system.c_str(),L"stanton")!=0)
        swprintf_s(line,L"%s — %s, система %s. СУЩНОСТЬ: %s; прибытие %.0f м.\nВнимание: при запуске загружена только Stanton — старт в этой системе пока невозможен.",
                   row.name.c_str(),row.type.c_str(),row.system.c_str(),row.entity.c_str(),row.arrival);
    else
        swprintf_s(line,L"%s — %s, система %s. Сущность: %s; прибытие по каталогу %.0f м.",
                   row.name.c_str(),row.type.c_str(),row.system.c_str(),row.entity.c_str(),row.arrival);
    SetWindowTextW(GetDlgItem(wnd,pfPlaceInfo),line);
    wchar_t alt[32]; swprintf_s(alt,L"%.0f",(std::max)(50.0,row.arrival));
    SetWindowTextW(GetDlgItem(wnd,pfAlt),alt);
}
static bool ProfilePlaceMatches(const PlaceRow& row,const wstring& query) {
    return ProfileShipMatches(row.name,query)||ProfileShipMatches(row.entity,query);
}
static void RefillPlaces(HWND wnd,FlightProfileSearch& search) {
    if(search.updating)return;
    search.updating=true;
    const int sys=(int)SendMessageW(GetDlgItem(wnd,pfSystem),CB_GETCURSEL,0,0);
    const int type=(int)SendMessageW(GetDlgItem(wnd,pfPlaceType),CB_GETCURSEL,0,0);
    wchar_t query[128]={}; GetWindowTextW(GetDlgItem(wnd,pfPlaceSearch),query,128);
    const wstring system=sys>0&&(size_t)sys<=search.systems.size()?search.systems[sys-1]:wstring();
    const wstring placeType=type>0&&(size_t)type<=search.placeTypes.size()?search.placeTypes[type-1]:wstring();
    HWND list=GetDlgItem(wnd,pfPlaceList);
    SendMessageW(list,LB_RESETCONTENT,0,0);
    search.placeView.clear();
    for(size_t i=0;i<search.places.size();++i) {
        const auto& row=search.places[i];
        if(!system.empty()&&row.system!=system)continue;
        if(!placeType.empty()&&row.type!=placeType)continue;
        if(query[0]&&!ProfilePlaceMatches(row,query))continue;
        wstring item=row.name+L" — "+row.type;
        if(system.empty())item+=L" ("+row.system+L")";
        SendMessageW(list,LB_ADDSTRING,0,(LPARAM)item.c_str());
        search.placeView.push_back(i);
    }
    if(!search.placeView.empty())SendMessageW(list,LB_SETCURSEL,0,0);
    search.updating=false;
    UpdatePlaceInfo(wnd,search);
}
static void RefillProfileShips(HWND wnd,FlightProfileSearch& search) {
    if(search.updating)return;
    search.updating=true;
    const int man=(int)SendMessageW(GetDlgItem(wnd,pfManufacturer),CB_GETCURSEL,0,0);
    const int type=(int)SendMessageW(GetDlgItem(wnd,pfShipType),CB_GETCURSEL,0,0);
    const bool hide=SendMessageW(GetDlgItem(wnd,pfHideAI),BM_GETCHECK,0,0)==BST_CHECKED;
    wchar_t query[128]={}; GetWindowTextW(GetDlgItem(wnd,pfShip),query,128);
    const wstring manufacturer=man>0&&(size_t)man<=search.manufacturers.size()?search.manufacturers[man-1]:wstring();
    const wstring shipType=type>0&&(size_t)type<=search.shipTypes.size()?search.shipTypes[type-1]:wstring();
    HWND combo=GetDlgItem(wnd,pfShip);
    SendMessageW(combo,WM_SETREDRAW,FALSE,0);
    SendMessageW(combo,CB_RESETCONTENT,0,0);
    search.view.clear();
    size_t matches=0;
    for(size_t i=0;i<search.ships.size();++i) {
        const auto& ship=search.ships[i];
        const auto it=search.meta.find(ship.cls);
        if(manufacturer.size()&&(it==search.meta.end()||it->second.manufacturer!=manufacturer))continue;
        if(shipType.size()&&(it==search.meta.end()||it->second.type!=shipType))continue;
        if(hide&&ProfileHasVariant(ship.cls))continue;
        const wstring model=it==search.meta.end()?wstring():it->second.model;
        if(query[0]&&!ProfileShipMatches(ship.label,query)&&!ProfileShipMatches(ship.cls,query)&&!ProfileShipMatches(model,query))continue;
        SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)ship.label.c_str());
        search.view.push_back(i);
        ++matches;
    }
    SendMessageW(combo,WM_SETREDRAW,TRUE,0);InvalidateRect(combo,nullptr,TRUE);
    wchar_t count[160];
    swprintf_s(count,L"Найдено кораблей: %zu. Введите часть названия и выберите из списка.",matches);
    SetWindowTextW(GetDlgItem(wnd,pfMatches),count);
    search.updating=false;
}
static const FlightProfileSearch::Ship* ResolveProfileShip(const FlightProfileSearch& search,const wstring& text) {
    for(const auto& ship:search.ships)if(ship.cls==text)return &ship;
    const FlightProfileSearch::Ship* found=nullptr;
    for(const auto& ship:search.ships)if(ship.label==text) {
        if(found)return nullptr; // ambiguous display label must not select the wrong class
        found=&ship;
    }
    return found;
}
static bool SelfTestProfileShipNames() {
    FlightProfileSearch search;
    for(auto cls:{L"AEGS_Gladius",L"DRAK_Cutlass_Black",L"AEGS_Gladius_PU_AI_CIV"})
        search.ships.push_back({cls,ProfileShipLabel(cls)});
    const auto selected=ResolveProfileShip(search,L"Drake Cutlass Black");
    return ProfileShipLabel(L"AEGS_Gladius")==L"Aegis Gladius" &&
        selected && selected->cls==L"DRAK_Cutlass_Black" &&
        ResolveProfileShip(search,L"AEGS_Gladius") && !ResolveProfileShip(search,L"gladius") &&
        ProfileShipLabel(L"AEGS_Gladius_PU_AI_CIV")!=ProfileShipLabel(L"AEGS_Gladius") &&
        ProfileShipMatches(search.ships[1].label,L"CUTLASS BLACK") &&
        ProfileHasVariant(L"AEGS_Gladius_PU_AI_CIV") && !ProfileHasVariant(L"DRAK_Cutlass_Black") &&
        ProfileFields(L" a | b | c ")==std::vector<wstring>{L"a",L"b",L"c"} &&
        ProfileDouble(L"-12.5")==-12.5 && ProfileInt(L"3000")==3000;
}
static LRESULT CALLBACK FlightProfileProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp) {
    auto search=[&]() -> FlightProfileSearch* { return (FlightProfileSearch*)GetWindowLongPtrW(wnd,GWLP_USERDATA); };
    if(msg==WM_CREATE) {
        auto state=new FlightProfileSearch;
        SetWindowLongPtrW(wnd,GWLP_USERDATA,(LONG_PTR)state);
        LoadProfileData(g_gui.here,*state);
        auto control=[&](const wchar_t* cls,const wchar_t* text,DWORD style,int id,int x,int y,int w,int h){
            auto c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,wnd,(HMENU)(INT_PTR)id,nullptr,nullptr);
            SendMessageW(c,WM_SETFONT,(WPARAM)g_gui.font,TRUE);return c;
        };
        Config cfg;FILE* old=g_log;g_log=nullptr;ReadConfig(g_gui.here+L"\\sc-offline.ini",cfg);g_log=old;
        control(L"STATIC",L"Начало полёта",0,0,18,14,600,22);
        auto start=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,pfStart,18,36,600,160);
        for(auto s:{L"Обычное место появления",L"Над выбранной точкой на выбранном корабле",L"Продолжить сохранённую сессию"})
            SendMessageW(start,CB_ADDSTRING,0,(LPARAM)s);
        const int startChoice=cfg.resume?2:(cfg.startEntity.empty()&&_wcsicmp(cfg.start.c_str(),L"Daymar")!=0?0:1);
        SendMessageW(start,CB_SETCURSEL,startChoice,0);
        control(L"STATIC",L"Точка старта",0,0,18,70,600,22);
        control(L"STATIC",L"Система",0,0,18,96,90,20);
        auto sys=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,pfSystem,110,92,190,300);
        AddComboItems(sys,state->systems,L"Все системы");
        control(L"STATIC",L"Тип",0,0,312,96,40,20);
        auto type=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,pfPlaceType,354,92,264,300);
        AddComboItems(type,state->placeTypes,L"Все типы");
        control(L"STATIC",L"Поиск точки: название или сущность",0,0,18,124,600,20);
        control(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,pfPlaceSearch,18,144,600,24);
        control(L"LISTBOX",L"",LBS_NOTIFY|WS_BORDER|WS_TABSTOP|WS_VSCROLL,pfPlaceList,18,176,600,140);
        control(L"STATIC",L"",0,pfPlaceInfo,18,322,600,36);
        control(L"STATIC",L"Высота над точкой, м",0,0,18,362,220,20);
        control(L"EDIT",L"3000",WS_BORDER|ES_NUMBER|WS_TABSTOP,pfAlt,240,358,80,24);
        control(L"STATIC",L"Корабль",0,0,18,392,600,22);
        control(L"STATIC",L"Производитель",0,0,18,418,100,20);
        auto man=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,pfManufacturer,122,414,180,300);
        AddComboItems(man,state->manufacturers,L"Все производители");
        control(L"STATIC",L"Тип",0,0,314,418,40,20);
        auto stype=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,pfShipType,356,414,262,300);
        AddComboItems(stype,state->shipTypes,L"Все типы");
        auto hide=control(L"BUTTON",L"Скрыть AI, NPC и тестовые варианты",BS_AUTOCHECKBOX|WS_TABSTOP,pfHideAI,18,442,600,24);
        SendMessageW(hide,BM_SETCHECK,BST_CHECKED,0);
        control(L"STATIC",L"Поиск по названию или классу: введите текст и выберите корабль из списка.",0,0,18,470,600,20);
        auto ship=control(L"COMBOBOX",L"",CBS_DROPDOWN|WS_TABSTOP|WS_VSCROLL,pfShip,18,490,600,260);
        control(L"STATIC",L"",0,pfMatches,18,520,600,20);
        auto check=control(L"BUTTON",L"Автосохранение раз в минуту",BS_AUTOCHECKBOX|WS_TABSTOP,pfAutosave,18,548,300,24);
        SendMessageW(check,BM_SETCHECK,cfg.autosave?BST_CHECKED:BST_UNCHECKED,0);
        control(L"STATIC",L"Продолжение использует сохранённое место и класс корабля.\nГруз, повреждения и ориентация не восстанавливаются.\nИзбранное и маршруты: M → «Полёт и задания».",0,0,18,578,600,54);
        control(L"BUTTON",L"Сохранить профиль",BS_DEFPUSHBUTTON|WS_TABSTOP,pfSave,18,644,240,34);
        control(L"BUTTON",L"Отмена",BS_PUSHBUTTON|WS_TABSTOP,pfCancel,278,644,180,34);
        control(L"STATIC",L"Имя в меню мода",0,0,18,690,170,22);
        wchar_t playerName[49] = {};
        GetPrivateProfileStringW(L"player",L"display_name",L"default_1",playerName,49,(g_gui.here+L"\\data\\player-profile.ini").c_str());
        auto nameEdit=control(L"EDIT",playerName,WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,pfPlayerName,188,688,200,26);
        SendMessageW(nameEdit,EM_SETLIMITTEXT,48,0);
        control(L"BUTTON",L"Сохранить имя",BS_PUSHBUTTON|WS_TABSTOP,pfSaveName,398,686,160,30);
        // Initial selections from the saved profile: system, type, place and ship.
        if(!cfg.startEntity.empty()) {
            for(size_t i=0;i<state->places.size();++i) {
                if(state->places[i].entity!=cfg.startEntity)continue;
                const auto sysIt=std::find(state->systems.begin(),state->systems.end(),state->places[i].system);
                if(sysIt!=state->systems.end())SendMessageW(sys,CB_SETCURSEL,(WPARAM)(sysIt-state->systems.begin()+1),0);
                const auto typeIt=std::find(state->placeTypes.begin(),state->placeTypes.end(),state->places[i].type);
                if(typeIt!=state->placeTypes.end())SendMessageW(type,CB_SETCURSEL,(WPARAM)(typeIt-state->placeTypes.begin()+1),0);
                break;
            }
        }
        RefillPlaces(wnd,*state);
        if(!cfg.startEntity.empty()) {
            for(size_t i=0;i<state->placeView.size();++i) {
                if(state->places[state->placeView[i]].entity==cfg.startEntity) {
                    SendMessageW(GetDlgItem(wnd,pfPlaceList),LB_SETCURSEL,(WPARAM)i,0);
                    UpdatePlaceInfo(wnd,*state);
                    break;
                }
            }
        }
        wchar_t alt[32]; swprintf_s(alt,L"%d",cfg.startAlt);
        SetWindowTextW(GetDlgItem(wnd,pfAlt),alt);
        RefillProfileShips(wnd,*state);
        const auto initial=ResolveProfileShip(*state,cfg.startShip);
        SetWindowTextW(ship,initial?initial->label.c_str():cfg.startShip.c_str());
        return 0;
    }
    if(msg==WM_COMMAND && search() && LOWORD(wp)==pfSaveName) {
        wchar_t name[49]={};GetWindowTextW(GetDlgItem(wnd,pfPlayerName),name,49);
        if(!name[0] || wcspbrk(name,L"\r\n=;[]\"")) { MessageBoxW(wnd,L"Введите имя без служебных символов.",L"Имя игрока",MB_OK);return 0; }
        if(!WritePrivateProfileStringW(L"player",L"display_name",name,(g_gui.here+L"\\data\\player-profile.ini").c_str())) {
            MessageBoxW(wnd,L"Не удалось сохранить имя.",L"Имя игрока",MB_OK);return 0;
        }
        AppendOutput(L"\nИмя для меню мода сохранено. Применится при следующем запуске игры.\n");return 0;
    }
    if(msg==WM_COMMAND && search() && (LOWORD(wp)==pfSystem||LOWORD(wp)==pfPlaceType)&&HIWORD(wp)==CBN_SELCHANGE) {
        RefillPlaces(wnd,*search());return 0;
    }
    if(msg==WM_COMMAND && search() && LOWORD(wp)==pfPlaceSearch&&HIWORD(wp)==EN_CHANGE) {
        RefillPlaces(wnd,*search());return 0;
    }
    if(msg==WM_COMMAND && search() && LOWORD(wp)==pfPlaceList&&HIWORD(wp)==LBN_SELCHANGE) {
        UpdatePlaceInfo(wnd,*search());return 0;
    }
    if(msg==WM_COMMAND && search() && (LOWORD(wp)==pfManufacturer||LOWORD(wp)==pfShipType)&&HIWORD(wp)==CBN_SELCHANGE) {
        RefillProfileShips(wnd,*search());return 0;
    }
    if(msg==WM_COMMAND && search() && LOWORD(wp)==pfHideAI&&HIWORD(wp)==BN_CLICKED) {
        RefillProfileShips(wnd,*search());return 0;
    }
    if(msg==WM_COMMAND && search() && LOWORD(wp)==pfShip&&HIWORD(wp)==CBN_EDITCHANGE) {
        RefillProfileShips(wnd,*search());return 0;
    }
    if(msg==WM_COMMAND && search() && LOWORD(wp)==pfSave) {
        wchar_t ship[256];GetWindowTextW(GetDlgItem(wnd,pfShip),ship,256);
        const int choice=(int)SendMessageW(GetDlgItem(wnd,pfStart),CB_GETCURSEL,0,0);
        const auto selected=ResolveProfileShip(*search(),ship);
        if(!search()->ships.empty() && !selected) {
            MessageBoxW(wnd,L"В поле остался поисковый текст. Выберите полное название корабля из найденного списка.",L"Профиль полёта",MB_OK);return 0;
        }
        const std::string cls=Narrow(selected?selected->cls:wstring(ship));
        if(cls.empty() || cls.size()>63 || cls.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos){
            MessageBoxW(wnd,L"Выберите корабль из списка.",L"Профиль полёта",MB_OK);return 0;
        }
        wstring entity,place,world; int alt=3000;
        if(choice==1) {
            const int index=(int)SendMessageW(GetDlgItem(wnd,pfPlaceList),LB_GETCURSEL,0,0);
            if(index<0||(size_t)index>=search()->placeView.size()) {
                MessageBoxW(wnd,L"Выберите точку старта из списка.",L"Профиль полёта",MB_OK);return 0;
            }
            const PlaceRow& row=search()->places[search()->placeView[index]];
            if(_wcsicmp(row.system.c_str(),L"stanton")!=0) {
                MessageBoxW(wnd,L"Старт в этой системе пока невозможен: при запуске загружена только Stanton. Выберите точку Stanton.",L"Профиль полёта",MB_OK);
                return 0;
            }
            entity=row.entity; place=row.name;
            wchar_t buf[128]; swprintf_s(buf,L"%.3f,%.3f,%.3f",row.x,row.y,row.z); world=buf;
            wchar_t altText[32]; GetWindowTextW(GetDlgItem(wnd,pfAlt),altText,32);
            alt=ProfileInt(altText);
            if(alt<50||alt>20000) { MessageBoxW(wnd,L"Высота: от 50 до 20000 метров.",L"Профиль полёта",MB_OK);return 0; }
        }
        const wstring ini=g_gui.here+L"\\sc-offline.ini";
        // Snapshot first: roll back all settings if any write fails.
        std::string original;const bool have=ReadAll(ini,original);
        const wstring legacy=(choice==1&&entity==L"OOC_Stanton_2b_Daymar")?L"Daymar":L"";
        const bool ok=SetIniValue(ini,"start_ship",cls.c_str()) &&
            SetIniValue(ini,"start_entity",Narrow(entity).c_str()) &&
            SetIniValue(ini,"start_place",Narrow(place).c_str()) &&
            SetIniValue(ini,"start_world",Narrow(world).c_str()) &&
            SetIniValue(ini,"start_alt",std::to_string(alt).c_str()) &&
            SetIniValue(ini,"start",Narrow(legacy).c_str()) &&
            SetIniValue(ini,"resume",choice==2?"on":"off") &&
            SetIniValue(ini,"autosave",SendMessageW(GetDlgItem(wnd,pfAutosave),BM_GETCHECK,0,0)==BST_CHECKED?"on":"off");
        if(!ok){if(have)WriteAll(ini,original);MessageBoxW(wnd,L"Не удалось сохранить профиль; проверьте доступ к sc-offline.ini.",L"Профиль полёта",MB_OK);return 0;}
        AppendOutput(L"\nПрофиль полёта сохранён. Нажмите «Играть» для запуска.\n");DestroyWindow(wnd);return 0;
    }
    if((msg==WM_COMMAND && LOWORD(wp)==pfCancel)||msg==WM_CLOSE){DestroyWindow(wnd);return 0;}
    if(msg==WM_NCDESTROY) {
        delete search();
        SetWindowLongPtrW(wnd,GWLP_USERDATA,0);
    }
    return DefWindowProcW(wnd,msg,wp,lp);
}
static void ShowFlightProfile(HWND parent) {
    static bool registered=false;if(!registered){WNDCLASSW c{};c.lpfnWndProc=FlightProfileProc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"sc-offline-flight-profile";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);registered=RegisterClassW(&c)!=0;}
    if(!registered)return;
    auto wnd=CreateWindowExW(WS_EX_DLGMODALFRAME,L"sc-offline-flight-profile",L"Профиль свободного полёта",WS_CAPTION|WS_SYSMENU|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,660,780,parent,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!wnd)return;EnableWindow(parent,FALSE);MSG m;
    while(IsWindow(wnd)&&GetMessageW(&m,nullptr,0,0)){if(!IsDialogMessageW(wnd,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
    EnableWindow(parent,TRUE);SetActiveWindow(parent);
}
