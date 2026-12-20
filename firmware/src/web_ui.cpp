//
// Created by thomasstahl on 17.12.26.
//

#include "web_ui.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <optional>

#include <Arduino.h>
#include <DNSServer.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>

#include "bell_drive.h"
#include "ota.h"
#include "schedule.h"

namespace bell_tower::web {
namespace {

constexpr char        setup_ssid[]      = "Glockenturm-Einrichtung";
constexpr uint16_t    dns_port          = 53;
constexpr time_t      valid_epoch       = 1'700'000'000;
constexpr uint8_t     test_strikes      = 3;
constexpr uint8_t     test_alarm_bursts = 3;
constexpr uint32_t    position_hold_ms  = 1500;
constexpr int         display_days[]    = {1, 2, 3, 4, 5, 6, 0}; // Monday first; bit 0 is Sunday
constexpr char const* day_short[]       = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
constexpr char const* day_long[]    = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
constexpr char const* month_short[] = {"Jan.", "Feb.", "März",  "Apr.", "Mai",  "Juni",
                                       "Juli", "Aug.", "Sept.", "Okt.", "Nov.", "Dez."};

// Stone wall, parchment panels with a gold double rule, stained-glass colours. Kept in flash.
constexpr char page_head[] PROGMEM = R"html(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Glockenturm</title><style>
:root{--color-stone:#e9e1d2;--color-stone-dark:#6b5d4f;--color-parchment:#fbf6ea;--color-ink:#2b2118;
--color-gold:#b8862b;--color-gold-light:#e3c27a;--color-crimson:#8c1d24;--color-crimson-dark:#5e1217;
--color-glass-blue:#1f3a78;--color-glass-green:#2f6b3a;--color-glass-amber:#d89a2b;
--font-serif:"Palatino Linotype",Palatino,"Book Antiqua",Georgia,serif;--shape-corner:6px;
--shadow-panel:0 2px 6px rgba(43,33,24,.18);--spacing:.9rem}
*{box-sizing:border-box}
body{margin:0;color:var(--color-ink);font-family:var(--font-serif);background:
repeating-linear-gradient(0deg,transparent 0 46px,rgba(107,93,79,.10) 46px 48px),
repeating-linear-gradient(90deg,transparent 0 94px,rgba(107,93,79,.07) 94px 96px),var(--color-stone)}
main{max-width:36rem;margin:auto;padding:0 var(--spacing) 2rem}
.tower-header{position:relative;margin:1rem auto .4rem;width:15rem;height:17rem;padding-top:2.2rem;
text-align:center;color:var(--color-parchment);background:linear-gradient(180deg,#3a2f26,#241c16);
clip-path:path("M0 272 L0 120 C0 54 54 6 120 0 C186 6 240 54 240 120 L240 272 Z")}
.rose-window{width:9.2rem;height:9.2rem;margin:0 auto;border-radius:50%;border:4px solid var(--color-gold);
background:radial-gradient(circle,var(--color-gold-light) 0 14%,transparent 15%),
radial-gradient(circle,transparent 0 58%,var(--color-gold) 59% 61%,transparent 62%),
conic-gradient(var(--color-crimson) 0 30deg,var(--color-glass-blue) 0 60deg,var(--color-glass-amber) 0 90deg,
var(--color-glass-green) 0 120deg,var(--color-crimson) 0 150deg,var(--color-glass-blue) 0 180deg,
var(--color-glass-amber) 0 210deg,var(--color-glass-green) 0 240deg,var(--color-crimson) 0 270deg,
var(--color-glass-blue) 0 300deg,var(--color-glass-amber) 0 330deg,var(--color-glass-green) 0 360deg);
box-shadow:0 0 18px rgba(227,194,122,.45),inset 0 0 12px rgba(0,0,0,.5);display:grid;place-items:center}
.rose-window svg{width:4.6rem;filter:drop-shadow(0 2px 2px rgba(0,0,0,.6))}
.tower-title{margin:.9rem 0 0;font-size:1.55rem;font-variant:small-caps;letter-spacing:.12em;
color:var(--color-gold-light)}
.tower-subtitle{margin:.1rem 0 0;font-size:.85rem;font-style:italic;opacity:.8}
.panel{margin:var(--spacing) 0;padding:.4rem var(--spacing) var(--spacing);background:var(--color-parchment);
border:1px solid var(--color-gold);outline:3px double var(--color-gold);outline-offset:-7px;
border-radius:var(--shape-corner);box-shadow:var(--shadow-panel)}
.panel-title{margin:.55rem 0 .7rem;font-size:1.05rem;font-variant:small-caps;letter-spacing:.1em;
color:var(--color-crimson);text-align:center}
.panel-title::before,.panel-title::after{content:"\2720";margin:0 .5rem;color:var(--color-gold);font-size:.8em}
details.panel>summary{list-style:none;cursor:pointer}
details.panel>summary::-webkit-details-marker{display:none}
details.panel:not([open]){padding-bottom:.4rem}
.status{display:grid;grid-template-columns:1fr 1fr;gap:.6rem;text-align:center}
.status-value{display:block;font-size:1.6rem;color:var(--color-glass-blue)}
.status-label{font-size:.8rem;font-variant:small-caps;letter-spacing:.08em;color:var(--color-stone-dark)}
.status-next{grid-column:1/-1;padding:.5rem;border-top:1px solid var(--color-gold-light)}
.status-next .status-value{color:var(--color-crimson)}
.field{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,10rem);gap:.6rem;align-items:center;
margin:.45rem 0}
input,select{width:100%;min-width:0;padding:.35rem .45rem;font:inherit;color:var(--color-ink);
background:#fffdf7;border:1px solid var(--color-gold);border-radius:4px}
.row-title{margin:.8rem 0 .2rem;font-style:italic;color:var(--color-stone-dark)}
.time-span{display:grid;grid-template-columns:minmax(0,1fr) auto minmax(0,1fr);gap:.4rem;align-items:center}
.strikes{display:flex;gap:.4rem;align-items:center;font-style:italic}
.days{display:flex;flex-wrap:wrap;justify-content:center;gap:.35rem;margin:.4rem 0}
.day input{display:none}
.day span{display:grid;place-items:center;width:2.5rem;height:2.5rem;border-radius:50%;
border:2px solid var(--color-gold);font-size:.8rem;font-variant:small-caps;color:var(--color-stone-dark);
background:#fffdf7;cursor:pointer}
.day input:checked+span{color:var(--color-parchment);
background:radial-gradient(circle,var(--color-glass-blue) 55%,var(--color-crimson-dark));
box-shadow:0 0 0 2px var(--color-gold-light) inset}
.actions{display:flex;flex-wrap:wrap;justify-content:center;gap:.6rem;margin-top:.8rem}
.button{padding:.6rem 1.2rem .5rem;font:inherit;font-variant:small-caps;letter-spacing:.08em;
color:var(--color-parchment);background:linear-gradient(180deg,var(--color-crimson),var(--color-crimson-dark));
border:2px solid var(--color-gold);border-radius:999px 999px var(--shape-corner) var(--shape-corner);cursor:pointer}
.button-quiet{padding:.5rem .9rem .4rem;color:var(--color-ink);
background:linear-gradient(180deg,#fffdf7,var(--color-stone))}
.button-danger{background:linear-gradient(180deg,#4a4038,#2b2118)}
.button-large{font-size:1.15rem;padding:.8rem 1.8rem .6rem}
.hint{margin:.3rem 0 0;font-size:.82rem;font-style:italic;color:var(--color-stone-dark);text-align:center}
footer{text-align:center;font-size:.8rem;color:var(--color-stone-dark)}
</style></head><body><main><header class="tower-header"><div class="rose-window">
<svg viewBox="0 0 64 64" aria-hidden="true"><path d="M30 4h4v6h-4z" fill="#e3c27a"/>
<path d="M32 9c-11 0-17 9-17 20v12c0 4-3 7-7 9v4h48v-4c-4-2-7-5-7-9V29c0-11-6-20-17-20z" fill="#e3c27a"
stroke="#7a5418" stroke-width="2"/><path d="M20 44h24" stroke="#7a5418" stroke-width="2"/>
<circle cx="32" cy="58" r="4" fill="#b8862b" stroke="#7a5418" stroke-width="2"/></svg></div>
<h1 class="tower-title">Glockenturm</h1><p class="tower-subtitle">St. Playmobil</p></header>)html";

constexpr char page_tail[] PROGMEM = "</main></body></html>";

struct ClockTime {
    uint8_t hour;
    uint8_t minute;
};

ESP8266WebServer server(80);
DNSServer        dns;
Config*          active_config     = nullptr;
Mode             active_mode       = Mode::Station;
bool             routes_registered = false;
bool             client_seen       = false;
bool             sleep_requested   = false;
bool             restart_requested = false;
// Where the crank stands: at rest after each ring, otherwise where the last calibration move left it.
uint16_t last_position_us = 1500;
uint32_t last_request_ms  = 0;
char     chunk[512];
char     escaped[200];

void touch() {
    client_seen     = true;
    last_request_ms = millis();
}

void send_chunk(char const* format, ...) __attribute__((format(printf, 1, 2)));

void send_chunk(char const* format, ...) {
    va_list args;
    va_start(args, format);
    int const written = vsnprintf(chunk, sizeof(chunk), format, args);
    va_end(args);
    if(written > 0) {
        server.sendContent(chunk, std::min<size_t>(static_cast<size_t>(written), sizeof(chunk) - 1));
    }
}

// HTML-escapes into a shared buffer; use the result once per send_chunk call.
char const* escape(char const* text) {
    size_t out = 0;
    for(; *text != '\0' && out + 7 < sizeof(escaped); ++text) {
        char const* replacement = nullptr;
        switch(*text) {
        case '&':
            replacement = "&amp;";
            break;
        case '<':
            replacement = "&lt;";
            break;
        case '>':
            replacement = "&gt;";
            break;
        case '"':
            replacement = "&quot;";
            break;
        case '\'':
            replacement = "&#39;";
            break;
        default:
            break;
        }
        if(replacement != nullptr) {
            size_t const length = std::strlen(replacement);
            std::memcpy(escaped + out, replacement, length);
            out += length;
        } else {
            escaped[out++] = *text;
        }
    }
    escaped[out] = '\0';
    return escaped;
}

char const* strikes_word(unsigned count) {
    return count == 1 ? "Schlag" : "Schläge";
}

template<size_t N>
void copy_arg(char const* name, char (&target)[N]) {
    String const value = server.arg(name);
    std::strncpy(target, value.c_str(), N - 1);
    target[N - 1] = '\0';
}

long arg_number(char const* name, long fallback) {
    return server.hasArg(name) ? server.arg(name).toInt() : fallback;
}

std::optional<ClockTime> arg_time(char const* name) {
    unsigned hour   = 0;
    unsigned minute = 0;
    if(std::sscanf(server.arg(name).c_str(), "%u:%u", &hour, &minute) != 2 || hour > 23 || minute > 59) {
        return std::nullopt;
    }
    return ClockTime{static_cast<uint8_t>(hour), static_cast<uint8_t>(minute)};
}

uint8_t arg_days(char const* prefix) {
    uint8_t mask = 0;
    for(int day = 0; day < 7; ++day) {
        char name[12];
        snprintf(name, sizeof(name), "%s%d", prefix, day);
        if(server.hasArg(name)) {
            mask |= static_cast<uint8_t>(1u << day);
        }
    }
    return mask;
}

void send_days(char const* prefix, uint8_t mask) {
    send_chunk("<div class=\"days\">");
    for(int const day : display_days) {
        send_chunk("<label class=\"day\"><input type=\"checkbox\" name=\"%s%d\"%s><span>%s</span></label>", prefix, day,
                   (mask & (1u << day)) != 0 ? " checked" : "", day_short[day]);
    }
    send_chunk("</div>");
}

void send_number(char const* label, char const* name, long value, long low, long high) {
    send_chunk("<label class=\"field\">%s<input type=\"number\" name=\"%s\" min=\"%ld\" max=\"%ld\" value=\"%ld\">"
               "</label>",
               label, name, low, high, value);
}

void send_text(char const* label, char const* name, char const* value) {
    send_chunk("<label class=\"field\">%s<input name=\"%s\" value=\"%s\"></label>", label, name, escape(value));
}

void send_time_input(char const* name, uint8_t hour, uint8_t minute) {
    send_chunk("<input type=\"time\" name=\"%s\" value=\"%02u:%02u\">", name, static_cast<unsigned>(hour),
               static_cast<unsigned>(minute));
}

void send_status(Config const& config) {
    send_chunk("<section class=\"panel\"><h2 class=\"panel-title\">Heute</h2><div class=\"status\">");
    time_t const now = time(nullptr);
    if(now < valid_epoch) {
        send_chunk("<div class=\"status-next\"><span class=\"status-value\">–</span>"
                   "<span class=\"status-label\">Uhrzeit unbekannt</span></div>");
    } else {
        std::tm local{};
        localtime_r(&now, &local);
        send_chunk("<div><span class=\"status-value\">%02d:%02d</span><span class=\"status-label\">%s, %d. %s</span>"
                   "</div>",
                   local.tm_hour, local.tm_min, day_long[local.tm_wday], local.tm_mday, month_short[local.tm_mon]);
        if(config.start_hour == config.end_hour) {
            send_chunk("<div><span class=\"status-value\">ganztags</span>");
        } else {
            send_chunk("<div><span class=\"status-value\">%u – %u Uhr</span>", static_cast<unsigned>(config.start_hour),
                       static_cast<unsigned>(config.end_hour));
        }
        send_chunk("<span class=\"status-label\">Läutezeit</span></div>");

        auto const event = next_event(config, now);
        if(event) {
            std::tm when{};
            localtime_r(&event->at, &when);
            bool const today = when.tm_yday == local.tm_yday && when.tm_year == local.tm_year;
            send_chunk("<div class=\"status-next\"><span class=\"status-value\">%s%s%02d:%02d",
                       today ? "" : day_short[when.tm_wday], today ? "" : " ", when.tm_hour, when.tm_min);
            if(event->kind == EventKind::Alarm) {
                if(event->bursts == 0) {
                    send_chunk(" · bis Aus");
                } else {
                    send_chunk(" · %u×", static_cast<unsigned>(event->bursts));
                }
                send_chunk("</span><span class=\"status-label\">Weckglocke</span></div>");
            } else {
                unsigned const quarters = event->chime.quarters;
                unsigned const hours    = event->chime.hours;
                if(hours == 0) {
                    send_chunk(" · %u %s", quarters, strikes_word(quarters));
                } else {
                    send_chunk(" · %u + %u %s", quarters, hours, strikes_word(hours));
                }
                send_chunk("</span><span class=\"status-label\">Nächstes Läuten</span></div>");
            }
        } else {
            send_chunk("<div class=\"status-next\"><span class=\"status-value\">–</span>"
                       "<span class=\"status-label\">Kein Läuten geplant</span></div>");
        }
    }
    send_chunk("</div><form class=\"actions\" method=\"post\" action=\"/test\">"
               "<input type=\"hidden\" name=\"strikes\" value=\"%u\">"
               "<button class=\"button button-large\" type=\"submit\">Glocke läuten</button></form></section>",
               static_cast<unsigned>(test_strikes));
}

void send_schedule(Config const& config) {
    send_chunk("<section class=\"panel\"><h2 class=\"panel-title\">Läuteplan</h2>"
               "<label class=\"field\">Läuten alle<select name=\"interval\">"
               "<option value=\"15\"%s>15 Minuten</option><option value=\"30\"%s>30 Minuten</option>"
               "<option value=\"60\"%s>Stunde</option></select></label>",
               config.interval_min == 15 ? " selected" : "", config.interval_min == 30 ? " selected" : "",
               config.interval_min == 60 ? " selected" : "");
    send_chunk("<div class=\"field\">Von – bis Uhr<div class=\"time-span\">"
               "<input type=\"number\" name=\"start_hour\" min=\"0\" max=\"23\" value=\"%u\"><span>–</span>"
               "<input type=\"number\" name=\"end_hour\" min=\"0\" max=\"23\" value=\"%u\"></div></div>",
               static_cast<unsigned>(config.start_hour), static_cast<unsigned>(config.end_hour));
    send_days("d", config.weekdays);
    send_chunk("</section>");
}

void send_strikes(Config const& config) {
    send_chunk("<section class=\"panel\"><h2 class=\"panel-title\">Schläge</h2>");
    send_number("Beim Einschalten", "greeting_strikes", config.greeting_strikes, 0, max_strikes);
    send_chunk("<p class=\"hint\">Erst die Viertel: ein Schlag um Viertel nach, zwei um halb, drei um Viertel vor, "
               "vier zur vollen Stunde. Zur vollen Stunde folgt nach einer Pause ein Schlag je Stunde.</p></section>");
}

void send_quiet_periods(Config const& config) {
    send_chunk("<section class=\"panel\"><h2 class=\"panel-title\">Ruhezeiten</h2>");
    for(size_t i = 0; i < quiet_period_count; ++i) {
        auto const& period = config.quiet_periods[i];
        char        name[12];
        send_chunk("<p class=\"row-title\">Ruhezeit %u</p><div class=\"time-span\">", static_cast<unsigned>(i + 1));
        snprintf(name, sizeof(name), "q%u_start", static_cast<unsigned>(i));
        send_time_input(name, period.start_hour, period.start_minute);
        send_chunk("<span>–</span>");
        snprintf(name, sizeof(name), "q%u_end", static_cast<unsigned>(i));
        send_time_input(name, period.end_hour, period.end_minute);
        send_chunk("</div>");
        snprintf(name, sizeof(name), "q%ud", static_cast<unsigned>(i));
        send_days(name, period.weekdays);
    }
    send_chunk("<p class=\"hint\">Eine Ruhezeit ohne Wochentage ist ausgeschaltet.</p></section>");
}

void send_alarms(Config const& config) {
    send_chunk("<section class=\"panel\"><h2 class=\"panel-title\">Weckglocke</h2>");
    for(size_t i = 0; i < alarm_count; ++i) {
        auto const& alarm = config.alarms[i];
        char        name[12];
        send_chunk("<p class=\"row-title\">Wecker %u</p><div class=\"time-span\">", static_cast<unsigned>(i + 1));
        snprintf(name, sizeof(name), "a%u_time", static_cast<unsigned>(i));
        send_time_input(name, alarm.hour, alarm.minute);
        send_chunk("<span>×</span><label class=\"strikes\"><input type=\"number\" name=\"a%u_bursts\" min=\"0\" "
                   "max=\"%u\" value=\"%u\"> Folgen</label></div>",
                   static_cast<unsigned>(i), static_cast<unsigned>(max_alarm_bursts),
                   static_cast<unsigned>(alarm.bursts));
        snprintf(name, sizeof(name), "a%ud", static_cast<unsigned>(i));
        send_days(name, alarm.weekdays);
    }
    send_chunk("<div class=\"actions\"><button class=\"button button-quiet\" type=\"submit\" formaction=\"/test\" "
               "name=\"alarm\" value=\"1\">Weckglocke testen</button></div>"
               "<p class=\"hint\">Die Weckglocke läutet in kurzen Folgen, auch in Ruhezeiten. Bei 0 Folgen läutet sie, "
               "bis der Turm ausgeschaltet wird. Ein Wecker ohne Wochentage ist ausgeschaltet.</p></section>");
}

void send_swing(Config const& config) {
    send_chunk("<details class=\"panel\"><summary><h2 class=\"panel-title\">Glockenschwung</h2></summary>");
    send_number("Ein Schwung (ms)", "half_swing_ms", config.half_swing_ms, min_half_swing_ms, max_half_swing_ms);
    send_number("Pause in Ruhelage (ms)", "rest_pause_ms", config.rest_pause_ms, 0, max_rest_pause_ms);
    send_number("Seite A (µs)", "pulse_a", config.pulse_side_a_us, 400, 2600);
    send_number("Ruhelage (µs)", "pulse_rest", config.pulse_rest_us, 400, 2600);
    send_number("Seite B (µs)", "pulse_b", config.pulse_side_b_us, 400, 2600);
    // The buttons name a field; the form posts the value typed into it, so a value can be tried before saving.
    send_chunk("<div class=\"actions\">"
               "<button class=\"button button-quiet\" type=\"submit\" formaction=\"/position\" name=\"field\" "
               "value=\"pulse_a\">Seite A</button>"
               "<button class=\"button button-quiet\" type=\"submit\" formaction=\"/position\" name=\"field\" "
               "value=\"pulse_rest\">Ruhelage</button>"
               "<button class=\"button button-quiet\" type=\"submit\" formaction=\"/position\" name=\"field\" "
               "value=\"pulse_b\">Seite B</button></div>"
               "<p class=\"hint\">Die Knöpfe fahren die eingetragenen Werte an, auch vor dem Speichern. Bei 0 ms Pause "
               "schwingt die Glocke von Seite zu Seite.</p></details>");
}

void send_network(Config const& config) {
    // The setup portal opens this section; afterwards it stays folded.
    send_chunk("<details class=\"panel\"%s><summary><h2 class=\"panel-title\">WLAN &amp; Uhrzeit</h2></summary>",
               active_mode == Mode::SetupPortal ? " open" : "");
    send_text("WLAN-Name", "wifi_ssid", config.wifi_ssid);
    // new-password stops browsers from filling in a saved password, which would replace the WiFi password on save.
    send_chunk("<label class=\"field\">Passwort<input type=\"password\" name=\"wifi_password\" "
               "autocomplete=\"new-password\" placeholder=\"unverändert\"></label>");
    send_text("Zeitserver", "ntp_server", config.ntp_server);
    send_text("Name im Netzwerk", "hostname", config.hostname);
    send_chunk("</details>");
}

void send_vestry() {
    send_chunk("<section class=\"panel\"><h2 class=\"panel-title\">Sakristei</h2><div class=\"actions\">"
               "<form method=\"post\" action=\"/sleep\"><button class=\"button button-quiet\" type=\"submit\">"
               "Fertig, jetzt schlafen</button></form>"
               "<form method=\"post\" action=\"/reset\" onsubmit=\"return confirm('Alle Einstellungen löschen?')\">"
               "<button class=\"button button-danger\" type=\"submit\">Werkseinstellungen</button></form>"
               "<a class=\"button button-quiet\" href=\"/update\">Firmware aktualisieren</a></div>"
               "<p class=\"hint\">Fünfmal kurz ein- und ausschalten setzt den Turm ebenfalls zurück.</p></section>");
}

void send_footer(Config const& config) {
    if(active_mode == Mode::SetupPortal) {
        send_chunk("<footer>%s · %s</footer>", setup_ssid, WiFi.softAPIP().toString().c_str());
        return;
    }
    send_chunk("<footer>%s.local · %s</footer>", escape(config.hostname), WiFi.localIP().toString().c_str());
}

void begin_page() {
    server.chunkedResponseModeStart(200, "text/html; charset=utf-8");
    server.sendContent_P(page_head);
}

void end_page() {
    server.sendContent_P(page_tail);
    server.chunkedResponseFinalize();
}

void send_message_page(char const* title, char const* text) {
    begin_page();
    send_chunk("<section class=\"panel\"><h2 class=\"panel-title\">%s</h2><p class=\"hint\">%s</p>"
               "<div class=\"actions\"><a class=\"button button-quiet\" href=\"/\">Zurück</a></div></section>",
               title, text);
    end_page();
}

void redirect_home() {
    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "");
}

void handle_root() {
    touch();
    Config const& config = *active_config;
    begin_page();
    send_status(config);
    send_chunk("<form method=\"post\" action=\"/save\">");
    send_schedule(config);
    send_strikes(config);
    send_quiet_periods(config);
    send_alarms(config);
    send_swing(config);
    send_network(config);
    send_chunk("<div class=\"actions\"><button class=\"button button-large\" type=\"submit\">Speichern</button></div>"
               "</form>");
    send_vestry();
    send_footer(config);
    end_page();
}

void read_quiet_periods(Config& updated) {
    for(size_t i = 0; i < quiet_period_count; ++i) {
        auto& period = updated.quiet_periods[i];
        char  name[12];
        snprintf(name, sizeof(name), "q%u_start", static_cast<unsigned>(i));
        if(auto const start = arg_time(name)) {
            period.start_hour   = start->hour;
            period.start_minute = start->minute;
        }
        snprintf(name, sizeof(name), "q%u_end", static_cast<unsigned>(i));
        if(auto const end = arg_time(name)) {
            period.end_hour   = end->hour;
            period.end_minute = end->minute;
        }
        snprintf(name, sizeof(name), "q%ud", static_cast<unsigned>(i));
        period.weekdays = arg_days(name);
    }
}

void read_alarms(Config& updated) {
    for(size_t i = 0; i < alarm_count; ++i) {
        auto& alarm = updated.alarms[i];
        char  name[14];
        snprintf(name, sizeof(name), "a%u_time", static_cast<unsigned>(i));
        if(auto const at = arg_time(name)) {
            alarm.hour   = at->hour;
            alarm.minute = at->minute;
        }
        snprintf(name, sizeof(name), "a%u_bursts", static_cast<unsigned>(i));
        alarm.bursts = static_cast<uint8_t>(std::clamp<long>(arg_number(name, alarm.bursts), 0, max_alarm_bursts));
        snprintf(name, sizeof(name), "a%ud", static_cast<unsigned>(i));
        alarm.weekdays = arg_days(name);
    }
}

void handle_save() {
    touch();
    Config updated = *active_config;
    copy_arg("wifi_ssid", updated.wifi_ssid);
    if(server.arg("wifi_password").length() > 0) {
        copy_arg("wifi_password", updated.wifi_password);
    }
    copy_arg("ntp_server", updated.ntp_server);
    copy_arg("hostname", updated.hostname);
    updated.interval_min     = static_cast<uint8_t>(arg_number("interval", updated.interval_min));
    updated.start_hour       = static_cast<uint8_t>(arg_number("start_hour", updated.start_hour));
    updated.end_hour         = static_cast<uint8_t>(arg_number("end_hour", updated.end_hour));
    updated.weekdays         = arg_days("d");
    updated.greeting_strikes = static_cast<uint8_t>(arg_number("greeting_strikes", updated.greeting_strikes));
    updated.half_swing_ms    = static_cast<uint16_t>(arg_number("half_swing_ms", updated.half_swing_ms));
    updated.pulse_side_a_us  = static_cast<uint16_t>(arg_number("pulse_a", updated.pulse_side_a_us));
    updated.pulse_side_b_us  = static_cast<uint16_t>(arg_number("pulse_b", updated.pulse_side_b_us));
    updated.pulse_rest_us    = static_cast<uint16_t>(arg_number("pulse_rest", updated.pulse_rest_us));
    updated.rest_pause_ms    = static_cast<uint16_t>(arg_number("rest_pause_ms", updated.rest_pause_ms));
    read_quiet_periods(updated);
    read_alarms(updated);
    sanitize(updated);

    bool const network_changed = std::strcmp(updated.wifi_ssid, active_config->wifi_ssid) != 0 ||
                                 std::strcmp(updated.wifi_password, active_config->wifi_password) != 0 ||
                                 std::strcmp(updated.hostname, active_config->hostname) != 0 ||
                                 active_mode == Mode::SetupPortal;
    *active_config = updated;
    save_config(*active_config);
    if(network_changed && has_wifi(*active_config)) {
        send_message_page("Gespeichert", "Der Glockenturm startet neu und verbindet sich mit dem WLAN.");
        restart_requested = true;
        return;
    }
    redirect_home();
}

void handle_test() {
    touch();
    if(server.arg("alarm") == "1") {
        ring_alarm(*active_config, test_alarm_bursts);
        last_position_us = active_config->pulse_rest_us;
    } else {
        auto const strikes =
            static_cast<uint8_t>(std::clamp<long>(arg_number("strikes", test_strikes), 1, max_strikes));
        ring(*active_config, strikes);
        last_position_us = active_config->pulse_rest_us;
    }
    touch();
    redirect_home();
}

void handle_position() {
    touch();
    // A button names the field whose typed value it moves to; "us" gives a pulse width directly.
    String const field    = server.arg("field");
    long const   fallback = field == "pulse_a"   ? active_config->pulse_side_a_us
                            : field == "pulse_b" ? active_config->pulse_side_b_us
                                                 : active_config->pulse_rest_us;
    bool const   known    = field == "pulse_a" || field == "pulse_b" || field == "pulse_rest";
    long const   wanted   = known ? arg_number(field.c_str(), fallback) : arg_number("us", fallback);
    auto const   pulse    = static_cast<uint16_t>(std::clamp<long>(wanted, 400, 2600));
    hold_position(last_position_us, pulse, position_hold_ms);
    last_position_us = pulse;
    redirect_home();
}

void handle_sleep() {
    touch();
    send_message_page("Gute Nacht", "Der Glockenturm schläft bis kurz vor dem nächsten Läuten.");
    sleep_requested = true;
}

void handle_reset() {
    touch();
    erase_config();
    send_message_page("Zurückgesetzt", "Alle Einstellungen sind gelöscht. Zum Einrichten mit dem WLAN "
                                       "„Glockenturm-Einrichtung“ verbinden.");
    restart_requested = true;
}

void handle_not_found() {
    if(active_mode == Mode::SetupPortal) {
        // Captive portal: phones open the settings page when every URL lands on it.
        touch();
        server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/");
        server.send(302, "text/plain", "");
        return;
    }
    server.send(404, "text/plain", "Nicht gefunden");
}

void register_routes() {
    if(routes_registered) {
        return;
    }
    server.on("/", HTTP_GET, handle_root);
    server.on("/save", HTTP_POST, handle_save);
    server.on("/test", HTTP_POST, handle_test);
    server.on("/position", HTTP_POST, handle_position);
    server.on("/sleep", HTTP_POST, handle_sleep);
    server.on("/reset", HTTP_POST, handle_reset);
    server.onNotFound(handle_not_found);
    // Every request keeps the board awake, the firmware upload page included.
    server.addHook([](String const&, String const&, WiFiClient*, ESP8266WebServer::ContentTypeFunction) {
        touch();
        return ESP8266WebServer::CLIENT_REQUEST_CAN_CONTINUE;
    });
    routes_registered = true;
}

} // namespace

Outcome serve(Config& config, Mode mode, uint32_t wait_for_client_ms, uint32_t client_idle_ms) {
    active_config     = &config;
    last_position_us  = config.pulse_rest_us;
    active_mode       = mode;
    client_seen       = false;
    sleep_requested   = false;
    restart_requested = false;

    if(mode == Mode::SetupPortal) {
        WiFi.mode(WIFI_AP);
        WiFi.softAP(setup_ssid);
        dns.start(dns_port, "*", WiFi.softAPIP());
    } else {
        MDNS.begin(config.hostname);
        MDNS.addService("http", "tcp", 80);
    }
    register_routes();
    if(mode == Mode::Station) {
        ota::begin(server, config.hostname);
    }
    server.begin();

    uint32_t const start   = millis();
    Outcome        outcome = Outcome::NoClient;
    for(;;) {
        server.handleClient();
        if(mode == Mode::SetupPortal) {
            dns.processNextRequest();
        } else {
            MDNS.update();
            ota::handle();
        }
        if(restart_requested) {
            outcome = Outcome::RestartRequested;
            break;
        }
        if(sleep_requested) {
            outcome = Outcome::ClientDone;
            break;
        }
        uint32_t const now = millis();
        if(client_seen) {
            if(now - last_request_ms > client_idle_ms) {
                outcome = Outcome::ClientDone;
                break;
            }
        } else if(wait_for_client_ms != 0 && now - start > wait_for_client_ms) {
            break;
        }
        delay(2);
    }

    // Lets the last response leave before the radio goes down.
    uint32_t const flush_start = millis();
    while(millis() - flush_start < 300) {
        server.handleClient();
        delay(5);
    }
    server.stop();
    if(mode == Mode::SetupPortal) {
        dns.stop();
    } else {
        MDNS.close();
    }
    return outcome;
}

} // namespace bell_tower::web
