// The npc built-in's menu tab: NPCs, and the NPC picker the Crew tab shares. Moved from menu.cpp
// unchanged; registered through sco.ui by npc_plugin.cpp and drawn by the menu shell.
#include "tabs.h"
#include "../menu.h"
#include "../menu_ui.h"
#include "../companion.h"
#include "../npc.h"
#include "../npc_label.h"
#include "../third_party/imgui/imgui.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <unordered_map>

// --- NPC picker, shared by the NPCs and Crew tabs -------------------------------------------

int g_npcPick = 0;

bool NpcPicker() {
    static char filter[64] = "";
    const int npcs = Menu_NpcCount();
    if (npcs < 0) { Hint("Загрузка NPC — сначала войдите в игровой мир…"); return false; }
    if (npcs == 0) { Hint("NPC не найдены. Проверьте data\\npcs.txt."); return false; }
    static std::vector<std::string> labels, searchable;
    if(static_cast<int>(labels.size())!=npcs) {
        labels.clear();searchable.clear();
        std::unordered_map<std::string,int> duplicates;
        for(int i=0;i<npcs;++i) { labels.push_back(NpcDisplayLabel(Menu_NpcName(i)));++duplicates[labels.back()]; }
        for(int i=0;i<npcs;++i) {
            searchable.push_back(labels[i]+" "+Menu_NpcName(i));
            if(duplicates[labels[i]]>1) labels[i]+=" ["+std::string(Menu_NpcName(i))+"]";
        }
    }
    if (g_npcPick >= npcs) g_npcPick = 0;
    if (ImGui::Button("Выбрать законопослушную охрану для проверки", ImVec2(-1, 0))) {
        strcpy_s(filter, "GroundCombat_NPC_Security_Lawful");
        for (int i = 0; i < npcs; ++i)
            if (MatchesFilter(Menu_NpcName(i), filter)) { g_npcPick = i; break; }
    }
    if (SearchBox("##npcFilter", "Поиск NPC", filter, sizeof(filter)))
        for (int i = 0; i < npcs; ++i)
            if (MatchesFilter(searchable[i].c_str(), filter)) { g_npcPick = i; break; }
    int matches=0;
    for(int i=0;i<npcs;++i) if(MatchesFilter(searchable[i].c_str(),filter)) ++matches;
    if(matches) ImGui::TextDisabled("Найдено: %d",matches);
    else Hint("Совпадений нет. Измените или очистите поиск.");
    ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo("##npc", labels[g_npcPick].c_str(), ImGuiComboFlags_HeightLarge)) {
        for (int i = 0; i < npcs; ++i) {
            const char* name = Menu_NpcName(i);
            if (!MatchesFilter(searchable[i].c_str(), filter)) continue;
            ImGui::PushID(i);
            if (ImGui::Selectable(labels[i].c_str(), i == g_npcPick)) g_npcPick = i;
            ImGui::SetItemTooltip("%s", name);
            if (i == g_npcPick) ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    return matches > 0;
}

void DrawNpcsTab(void*, void*) {
    SectionHeading("Компаньон: проверка интерфейса ИИ");
    Hint(Menu_CompanionBridgeStatus());
    const char* result = Menu_CompanionResultStatus();
    if (result[0]) Hint(result);
    if (ImGui::Button("Проверить загрузку модуля", ImVec2(-1, 0))) Menu_RequestCompanionProbe();
    if (ImGui::Button("Проверить отношение NPC к игроку", ImVec2(-1, 0))) Menu_RequestCompanionAction(7);
    Hint("Чтение фракций, личной враждебности и агрессии. Отсутствие личной враждебности ещё не гарантирует мирное поведение.");
    Hint("Экспериментальные команды: последний NPC, созданный этим модом. Работа в игре ещё не подтверждена.");
    static uint64_t checkedNpc = 0;
    static bool peaceful = false, followingObserved = false;
    const uint64_t currentNpc = LastSpawnedNpcId();
    if (checkedNpc != currentNpc) {
        checkedNpc = currentNpc; peaceful = false; followingObserved = false;
        Menu_ConfirmCompanionPeaceful(false);
    }
    if (ImGui::Checkbox("Этот NPC сейчас не атакует меня", &peaceful)) {
        Menu_ConfirmCompanionPeaceful(peaceful);
        followingObserved = false;
    }
    Hint("При неизвестной фракции игрока запрос лидера не меняет фракции. Союзничество этим ещё не подтверждено.");
    ImGui::BeginDisabled(!peaceful);
    if (ImGui::Button("1. Назначить игрока лидером", ImVec2(-1, 0))) Menu_RequestCompanionAction(1);
    if (ImGui::Button("2. Следовать (бой запрещён)", ImVec2(-1, 0))) Menu_RequestCompanionAction(2);
    if (ImGui::Button("Ожидать", ImVec2(-1, 0))) Menu_RequestCompanionAction(3);
    if (ImGui::Button("Вернуться ко мне", ImVec2(-1, 0))) Menu_RequestCompanionAction(5);
    ImGui::EndDisabled();
    ImGui::Checkbox("Проверил: NPC следует за мной и не атакует", &followingObserved);
    ImGui::BeginDisabled(!peaceful || !followingObserved);
    if (ImGui::Button("Охранять меня — пробная команда", ImVec2(-1, 0))) Menu_RequestCompanionAction(4);
    ImGui::EndDisabled();
    Hint("Сначала проверьте следование и отношение NPC к вам. Совпадение фракций ещё не доказывает отсутствие личной враждебности.");
    SectionHeading("Создание NPC");
    if (!NpcPicker()) return;
    static int howMany = 1;
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderInt("##howMany", &howMany, 1, 10, howMany == 1 ? "1 NPC" : "NPC: %d");
    if (PrimaryButton("Создать передо мной")) { Menu_RequestNpc(g_npcPick, howMany); MenuClose(); }
    if (ImGui::Button("Убрать созданных NPC", ImVec2(-1, 0))) Menu_RequestClearNpcs();
    Hint("Удаляет всех NPC, созданных этим меню, включая экипаж.");
}
