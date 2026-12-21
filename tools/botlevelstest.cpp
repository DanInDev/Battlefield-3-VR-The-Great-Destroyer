// The bots' difficulties (#113): server\bot-difficulty.txt's table, the launcher's names for it (src/launcher/botlevels.h), and the scripts and
// launcher wired to it. Run from the project's folder (it reads server\bot-difficulty.txt, server\vu-server.ps1, server\host.ps1, src\launcher\main.cpp).
//   1  the table: each row "<level> <setting> <value>"; the levels botlevels::kLevels in that order; every level sets the same 17 settings, each
//      one fun-bots 3.6 has, each value a number or true/false
//   2  the levels as the owner asked (2026-12-21): peaceful bots never attack the player; easy the owner's set (damage 0.3, the knife 0.5, aim
//      errors 24/12/32, reaction 1.0); medium fun-bots' own defaults; hard and extreme each aim at least as well and react at least as fast as the
//      level before; extreme aims for the head
//   3  botlevels: Find by name in any case, Next round the five from none, the button's labels
//   4  the wiring: vu-server.ps1's difficulty action and its re-set after a mod reload, host.ps1 -Difficulty, the launcher's Bots button and Start
// Usage: botlevelstest

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../src/launcher/botlevels.h"

namespace {

int g_counted = 0, g_failed = 0;

void Check(bool ok, const char* fmt, ...) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    printf("  %s  ", ok ? "PASS" : "FAIL");
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    printf("\n");
}

std::string Read(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream all;
    all << in.rdbuf();
    return all.str();
}

using Table = std::map<std::string, std::map<std::string, std::string>>;

const char* const kSettings[] = {"BotsAttackPlayers", "ShootBackIfHit",     "DamageFactorAssault", "DamageFactorCarabine", "DamageFactorLMG",
                                 "DamageFactorPDW",   "DamageFactorSniper", "DamageFactorShotgun", "DamageFactorPistol",   "DamageFactorKnife",
                                 "DamageFactorVehicles", "BotAimError",     "BotSniperAimError",   "BotSupportAimError",   "ReactionTime",
                                 "AimForHead",        "AimForHeadSupport"};

double Number(const Table& t, const std::string& level, const char* setting) {
    const auto l = t.find(level);
    if (l == t.end())
        return -1.0;
    const auto s = l->second.find(setting);
    return s == l->second.end() ? -1.0 : std::atof(s->second.c_str());
}

std::string Word(const Table& t, const std::string& level, const char* setting) {
    const auto l = t.find(level);
    if (l == t.end())
        return "";
    const auto s = l->second.find(setting);
    return s == l->second.end() ? "" : s->second;
}

}  // namespace

int main() {
    printf("1  the table\n");
    const std::string text = Read("server/bot-difficulty.txt");
    Check(!text.empty(), "server/bot-difficulty.txt read (run from the project's folder)");
    Table table;
    std::vector<std::string> order;
    bool rowsOk = true, valuesOk = true;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos || line[first] == '#')
            continue;
        std::istringstream words(line);
        std::string level, setting, value, extra;
        if (!(words >> level >> setting >> value) || (words >> extra)) {
            rowsOk = false;
            printf("    (not a row: %s)\n", line.c_str());
            continue;
        }
        if (table.find(level) == table.end())
            order.push_back(level);
        table[level][setting] = value;
        char* end = nullptr;
        std::strtod(value.c_str(), &end);
        if (value != "true" && value != "false" && (end == value.c_str() || *end != '\0'))
            valuesOk = false;
    }
    Check(rowsOk, "every row is <level> <setting> <value>");
    Check(valuesOk, "every value a number or true/false");
    bool orderOk = static_cast<int>(order.size()) == botlevels::kCount;
    for (int i = 0; orderOk && i < botlevels::kCount; ++i)
        orderOk = order[i] == botlevels::kLevels[i];
    Check(orderOk, "the levels are botlevels::kLevels, in order (%zu found)", order.size());
    const std::set<std::string> known(std::begin(kSettings), std::end(kSettings));
    for (const auto& [level, settings] : table) {
        bool same = settings.size() == known.size();
        for (const auto& [name, value] : settings)
            same = same && known.count(name) == 1;
        Check(same, "%s sets the same %zu fun-bots settings (%zu)", level.c_str(), known.size(), settings.size());
    }

    printf("2  the levels as asked\n");
    Check(Word(table, "peaceful", "BotsAttackPlayers") == "false" && Word(table, "peaceful", "ShootBackIfHit") == "false",
          "peaceful: the bots never attack the player, nor shoot back");
    for (const char* level : {"easy", "medium", "hard", "extreme"})
        Check(Word(table, level, "BotsAttackPlayers") == "true", "%s: the bots attack the player", level);
    bool easyDamage = true;
    for (const char* f : {"DamageFactorAssault", "DamageFactorCarabine", "DamageFactorLMG", "DamageFactorPDW", "DamageFactorSniper",
                          "DamageFactorShotgun", "DamageFactorPistol", "DamageFactorVehicles"})
        easyDamage = easyDamage && Number(table, "easy", f) == 0.3;
    Check(easyDamage && Number(table, "easy", "DamageFactorKnife") == 0.5, "easy: damage 0.3, the knife 0.5");
    Check(Number(table, "easy", "BotAimError") == 24.0 && Number(table, "easy", "BotSniperAimError") == 12.0 &&
              Number(table, "easy", "BotSupportAimError") == 32.0 && Number(table, "easy", "ReactionTime") == 1.0,
          "easy: aim errors 24/12/32, reaction 1.0");
    Check(Number(table, "medium", "BotAimError") == 6.0 && Number(table, "medium", "BotSniperAimError") == 3.0 &&
              Number(table, "medium", "BotSupportAimError") == 8.0 && Number(table, "medium", "ReactionTime") == 0.25 &&
              Number(table, "medium", "DamageFactorAssault") == 1.0 && Number(table, "medium", "DamageFactorKnife") == 1.5,
          "medium: fun-bots' own defaults (6/3/8, 0.25, damage 1.0, the knife 1.5)");
    const char* const climb[] = {"easy", "medium", "hard", "extreme"};
    for (int i = 1; i < 4; ++i) {
        bool better = true;
        for (const char* s : {"BotAimError", "BotSniperAimError", "BotSupportAimError", "ReactionTime"})
            better = better && Number(table, climb[i], s) <= Number(table, climb[i - 1], s) && Number(table, climb[i], s) >= 0.0;
        Check(better, "%s aims and reacts at least as well as %s", climb[i], climb[i - 1]);
    }
    Check(Number(table, "extreme", "BotAimError") < Number(table, "hard", "BotAimError") &&
              Number(table, "hard", "BotAimError") < Number(table, "medium", "BotAimError"),
          "hard and extreme each aim better than the level before");
    Check(Word(table, "extreme", "AimForHead") == "true" && Word(table, "hard", "AimForHead") == "false", "extreme aims for the head, hard doesn't");

    printf("3  botlevels\n");
    Check(botlevels::Find("Easy") == 1 && botlevels::Find("EXTREME") == 4 && botlevels::Find("brutal") == -1 && botlevels::Find(nullptr) == -1,
          "Find by name, any case; -1 for none");
    int level = -1;
    std::string walk;
    for (int i = 0; i < 6; ++i) {
        level = botlevels::Next(level);
        walk += std::string(i ? " " : "") + botlevels::kLevels[level];
    }
    Check(walk == "peaceful easy medium hard extreme peaceful", "Next from none: %s", walk.c_str());
    Check(std::string(botlevels::Label(-1)) == "Bots: as set" && std::string(botlevels::Label(1)) == "Bots: easy", "the button's labels");

    printf("4  the wiring\n");
    const std::string server = Read("server/vu-server.ps1"), host = Read("server/host.ps1"), launcher = Read("src/launcher/main.cpp");
    Check(server.find("'squad', 'difficulty')]") != std::string::npos && server.find("\t'difficulty' {") != std::string::npos,
          "vu-server.ps1: the difficulty action");
    Check(server.find("Join-Path $PSScriptRoot 'bot-difficulty.txt'") != std::string::npos, "vu-server.ps1 reads server\\bot-difficulty.txt");
    Check(server.find("$Words[0] -eq 'modList.ReloadExtensions'") != std::string::npos && server.find("Set-BotLevel $level $password") != std::string::npos,
          "vu-server.ps1 sets the remembered difficulty again after a mod reload");
    Check(host.find("[string]$Difficulty") != std::string::npos && host.find("Invoke-Server @('difficulty', $Difficulty)") != std::string::npos,
          "host.ps1 -Difficulty sets it after the squad");
    Check(launcher.find("case IDC_H_BOTS: NextBotLevel(dialog); break;") != std::string::npos &&
              launcher.find("RunHidden(dialog, script, L\"difficulty \" + name);") != std::string::npos &&
              launcher.find("command += L\" -Difficulty \" + Widen(botlevels::kLevels[app.botLevel]);") != std::string::npos,
          "the launcher: the Bots button sets it, Start passes it");

    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
