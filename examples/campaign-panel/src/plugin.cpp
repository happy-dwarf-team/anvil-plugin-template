// The player's country in a window, with no game addresses: no symbols.toml, so
// nothing to port when the game updates. It reads the campaign through
// anvil-game while the window is shown, hears the wars, and hands rows to the
// overlay: a heading per part, the country's numbers as columns.
#include <anvil/anvil.hpp>
#include <anvil/anvil_game.h>
#include <anvil/anvil_panel.h>

#include <format>
#include <iterator>
#include <string>

namespace {

enum : uint64_t { kCountry = 1, kWars = 2 };  // the headings' ids

struct CampaignPanel : anvil::Plugin {
    const AnvilGameWorldService* world = nullptr;  // NULL on a game build whose port left the world out
    const AnvilPanelService* panels = nullptr;
    AnvilPanel* panel = nullptr;
    bool shown = false;  // between SHOWN and HIDDEN: a hidden window reads nothing
    bool in_session = false;
    bool country_open = true, wars_open = true;
    std::string last_war = "none";

    // In a handler of the panel's or anvil-game's events: the only moments the
    // world answers.
    void refresh() {
        if (!shown || !in_session) return;
        if (world == nullptr) {
            const AnvilPanelRow row{.kind = ANVIL_PANEL_TEXT, .label = "Campaign data is not available on this game version."};
            panels->set_rows(panel, &row, 1, sizeof(AnvilPanelRow));
            return;
        }
        AnvilGameTag me{};
        AnvilGameCountry country{};
        country.size = sizeof(country);
        if (world->player(&me) != ANVIL_OK || world->country(me.text, &country) != ANVIL_OK) return;
        // A port may leave the wars out alone: 0 would be a wrong answer.
        uint32_t wars = 0;
        const bool has_wars = world->war_ids(nullptr, 0, &wars) == ANVIL_OK;

        const std::string treasury = std::format("{:.1f}", country.treasury / 1000.0);
        const std::string income = std::format("{:.1f}", country.monthly_income / 1000.0);
        const std::string stability = std::format("{:+}", country.stability / 1000);
        const std::string provinces = std::to_string(country.province_count);
        const std::string running = has_wars ? std::to_string(wars) : "not on this game version";
        const std::string title = std::format("Country {}", me.text);
        // A column row: `label` is the first cell, `cells` the others.
        const char* const header[] = {"Income", "Stability", "Provinces"};
        const char* const values[] = {income.c_str(), stability.c_str(), provinces.c_str()};

        AnvilPanelRow rows[8];
        uint32_t n = 0;
        // A heading folds what follows it; the player's click comes back as CHANGED.
        rows[n++] = {.kind = ANVIL_PANEL_HEADING, .label = title.c_str(), .id = kCountry, .state = country_open};
        if (country_open) {
            rows[n++] = {.kind = ANVIL_PANEL_COLUMNS, .label = "Treasury", .indent = 1, .state = 1, .cells = header,
                         .cell_count = 3};
            rows[n++] = {.kind = ANVIL_PANEL_COLUMNS, .label = treasury.c_str(), .indent = 1, .cells = values,
                         .cell_count = 3};
        }
        rows[n++] = {.kind = ANVIL_PANEL_HEADING, .label = "Wars", .id = kWars, .state = wars_open};
        if (wars_open) {
            rows[n++] = {.kind = ANVIL_PANEL_TEXT, .label = "In the world", .value = running.c_str(), .indent = 1};
            rows[n++] = {.kind = ANVIL_PANEL_TEXT, .label = "Latest", .value = last_war.c_str(), .indent = 1};
        }
        panels->set_rows(panel, rows, n, sizeof(AnvilPanelRow));
    }

    // The panel's events run like clicks: on the main thread after an outer
    // frame, so they may read the world. The overlay calls this through a C
    // pointer, unlike host.subscribe's handlers, so catch here: an exception
    // (refresh() allocates) must not leave it.
    void on_event(const AnvilPanelEvent& e) {
        switch (e.kind) {
        case ANVIL_PANEL_EVENT_SHOWN: shown = true; break;
        case ANVIL_PANEL_EVENT_HIDDEN: shown = false; return;
        case ANVIL_PANEL_EVENT_REFRESH: break;  // every second while shown, from set_refresh
        case ANVIL_PANEL_EVENT_CHANGED:
            (e.id == kCountry ? country_open : wars_open) = e.state != 0;
            break;
        default: return;  // a kind of a later overlay
        }
        refresh();
    }

    void load(anvil::Host& host) override {
        world = host.service<AnvilGameWorldService>(ANVIL_GAME_WORLD_SERVICE, ANVIL_GAME_WORLD_SERVICE_VERSION);
        panels = host.service<AnvilPanelService>(ANVIL_PANEL_SERVICE, ANVIL_PANEL_SERVICE_VERSION);
        if (panels == nullptr || !ANVIL_PANEL_HAS(panels, set_refresh)) {
            host.warn("no anvil-overlay.panel with events: this plugin needs Anvil 1.29 or newer");
            return;
        }
        if (world == nullptr) host.warn("no anvil-game.world: the port of anvil-game to this game build left it out");
        if (panels->create("My country", &panel) != ANVIL_OK) return;
        panels->on_event(panel, [](void* self, const AnvilPanelEvent* e) noexcept {
            try {
                static_cast<CampaignPanel*>(self)->on_event(*e);
            } catch (...) {
            }
        }, this);
        panels->set_refresh(panel, 1000);

        // The window belongs to a campaign: in the main menu it would stand empty.
        host.subscribe(ANVIL_GAME_EVENT_SESSION, [this](std::string_view, const void* payload) {
            in_session = static_cast<const AnvilGameSession*>(payload)->change == ANVIL_GAME_SESSION_STARTED;
            if (in_session) last_war = "none";
            panels->show(panel, in_session ? 1 : 0);  // SHOWN then fills it
        });
        host.subscribe(ANVIL_GAME_EVENT_WAR, [this](std::string_view, const void* payload) {
            const auto* war = static_cast<const AnvilGameWarChange*>(payload);
            last_war = std::format("{} {}", war->change == ANVIL_GAME_WAR_STARTED ? "began:" : "ended:", war->name);
            refresh();
        });
    }
};

}  // namespace

ANVIL_PLUGIN(CampaignPanel)
