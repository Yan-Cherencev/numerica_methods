#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <optional>
#include <vector>
#include <deque>
#include <string>
#include <algorithm>
#include <iterator>
#include <filesystem>
#include <limits>
#include <cmath>
#include <utility>

#include <SFML/Graphics.hpp>

#include <imgui.h>
#include <imgui-SFML.h>
#include <implot.h>

#include "bitsection.h"
#include "math_func.h"
#include "tests.h"   

// _______________________________________________________________ данные для графика

struct roots_plot {
    std::vector<double> bis_mu, bis_x;
    std::vector<double> new_mu, new_x;
};

inline void add_roots(std::vector<double>& mus, std::vector<double>& xs,
                      double mu, const std::vector<double>& roots) {
    for (double x : roots) {
        mus.push_back(mu);
        xs.push_back(x);
    }
}

struct config {
    int func_type;
    double p, q, s;
    double x_grid_step;
    double mu_step;
    double eps_x;
    double eps_y;
    double h;
    size_t max_iter;
};

// _______________________________________________________________ CSV

namespace csv_detail {

    constexpr char SEP = ',';

    inline std::string quote_if_needed(const std::string& s) {
        if (s.find_first_of(std::string(1, SEP) + "\"\r\n") == std::string::npos) {
            return s;
        }
        std::string r = "\"";
        for (char c : s) {
            if (c == '"') r += '"';
            r += c;
        }
        r += '"';
        return r;
    }

    template <typename T>
    std::string field(const T& v) {
        std::ostringstream oss;
        oss << v;
        return quote_if_needed(oss.str());
    }

    inline std::string num(double v) {
        std::ostringstream oss;
        oss << std::setprecision(std::numeric_limits<double>::max_digits10) << v;
        return oss.str();
    }

    inline std::string opt(const std::optional<double>& v) {
        return v ? num(*v) : std::string{};
    }
}

inline bool write_csv_header(std::ostream& out) {
    using csv_detail::SEP;
    const char* cols[] = { "mu", "method", "status", "iter_count", "discrepancy",
                           "root", "x0", "interval_left", "interval_right" };
    for (size_t i = 0; i < std::size(cols); ++i) {
        if (i) out << SEP;
        out << cols[i];
    }
    out << '\n';
    return static_cast<bool>(out);
}

inline bool save_result(std::ostream& out, const scan_result& r) {
    using namespace csv_detail;
    const bool is_bis = (r.type == METHOD_TYPE::BISECTION);

    out << num(r.mu) << SEP
        << field(r.type) << SEP
        << field(r.res.res) << SEP
        << r.res.iter_count << SEP
        << opt(r.res.discrepancy) << SEP
        << opt(r.res.root) << SEP
        << (is_bis ? std::string{} : num(r.x0)) << SEP
        << (is_bis ? num(r.interval.first) : std::string{}) << SEP
        << (is_bis ? num(r.interval.second) : std::string{}) << '\n';
    return static_cast<bool>(out);
}

inline bool save_result(std::ostream& out, const std::vector<scan_result>& rows) {
    for (const auto& r : rows) {
        if (!save_result(out, r)) return false;
    }
    return true;
}


bool load(std::ifstream& in, config& conf, std::string& err) {
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }
    
    std::string clean;
    bool skip = false;
    for (char c : text) {
        if (c == '#') skip = true;
        if (c == '\n') skip = false;
        if (!skip) clean += c;
    }

    static const char* names[] = { "func_type", "p", "q", "s", "x_grid_step",
                                   "mu_step", "eps_x", "eps_y", "h", "max_iter" };
    std::istringstream ss(clean);
    double v[10];
    for (int i = 0; i < 10; ++i) {
        if (!(ss >> v[i])) {
            err = "cannot read value #" + std::to_string(i + 1) + " (" + names[i] + ")";
            return false;
        }
    }
    conf.func_type = static_cast<int>(v[0]);
    conf.p = v[1]; conf.q = v[2]; conf.s = v[3];
    conf.x_grid_step = v[4]; conf.mu_step = v[5];
    conf.eps_x = v[6]; conf.eps_y = v[7]; conf.h = v[8];
    conf.max_iter = static_cast<size_t>(v[9]);
    return true;
}


// _______________________________________________________________ расчёт одного графика

struct run_stats {
    size_t bis_roots = 0;   // всего склеенных корней по всем mu
    size_t new_roots = 0;
};

struct scene {
    roots_plot plot;
    run_stats stats;
    double mu_lo = 0, mu_hi = 1, x_lo = 0, x_hi = 1;
    double x_step = 0;
    std::string name;
    std::string formula;
    std::string params;
};

template<typename Func>
void run_scan(Func& func, const config& cfg, root_scaner& ex, scene& sc, std::ostream* out) {
    sc.mu_lo = func.mu_interval.first;
    sc.mu_hi = func.mu_interval.second;
    sc.x_lo = func.x_interval.first;
    sc.x_hi = func.x_interval.second;

    
    const size_t n = static_cast<size_t>(std::floor((sc.mu_hi - sc.mu_lo) / cfg.mu_step + 1e-9));

    for (size_t k = 0; k <= n; ++k) {
        const double mu = sc.mu_lo + k * cfg.mu_step;
        auto f = [&func, mu](double x) { return func(x, mu); };

        auto results_bit = ex.scan_bisection(f, mu, sc.x_lo, sc.x_hi, cfg.x_grid_step);
        auto results_new = ex.scan_newton(f, mu, sc.x_lo, sc.x_hi, cfg.x_grid_step);

        if (out) {
            save_result(*out, results_bit);
            save_result(*out, results_new);
        }

        auto merged_bit = ex.merge_root(results_bit);
        auto merged_new = ex.merge_root(results_new);
        sc.stats.bis_roots += merged_bit.size();
        sc.stats.new_roots += merged_new.size();

        add_roots(sc.plot.bis_mu, sc.plot.bis_x, mu, merged_bit);
        add_roots(sc.plot.new_mu, sc.plot.new_x, mu, merged_new);
    }
}

scene compute(const config& cfg, std::ostream* out) {
    scene sc;
    if (cfg.mu_step <= 0 || cfg.x_grid_step <= 0 || cfg.s <= 0 || cfg.h <= 0) {
        return sc;
    }

    bisection bits(cfg.eps_x, cfg.eps_y, cfg.max_iter);
    newton newt(cfg.eps_x, cfg.eps_y, cfg.max_iter, cfg.h);
    root_scaner ex(bits, newt);

    sc.x_step = cfg.x_grid_step;
    {
        std::ostringstream o;
        o << "p=" << cfg.p << ", q=" << cfg.q << ", s=" << cfg.s
          << ", x step=" << cfg.x_grid_step << ", mu step=" << cfg.mu_step;
        sc.params = o.str();
    }

    switch (cfg.func_type) {
        case 1: {
            square f(cfg.p, cfg.q, cfg.s);
            sc.name = "square";
            sc.formula = "(x-p)^2 - (mu-q) = 0";
            run_scan(f, cfg, ex, sc, out);
        } break;
        case 2: {
            cube f(cfg.p, cfg.q, cfg.s);
            sc.name = "cube";
            sc.formula = "(x-p)^3 - 3s^2 (x-p) + mu - q = 0";
            run_scan(f, cfg, ex, sc, out);
        } break;
        case 3: {
            qwadro f(cfg.p, cfg.q, cfg.s);
            sc.name = "qwadro";
            sc.formula = "(x-p)^4 - 2s^2 (x-p)^2 + mu - q = 0";
            run_scan(f, cfg, ex, sc, out);
        } break;
        case 4: {
            trigon f(cfg.p, cfg.q, cfg.s);
            sc.name = "trigon";
            sc.formula = "cos((x-p)/s) - (mu-q) = 0";
            run_scan(f, cfg, ex, sc, out);
        } break;
        default: break;
    }
    return sc;
}

// с записью out.csv (все запуски со статусами)
scene recompute(const config& cfg, bool save_csv) {
    if (!save_csv) return compute(cfg, nullptr);
    std::ofstream out("out.csv");
    if (!out || !write_csv_header(out)) {
        std::cout << "Cannot write out.csv\n";
        return compute(cfg, nullptr);
    }
    return compute(cfg, &out);
}

// _______________________________________________________________ исследование шага сетки 

struct study_row {
    double step;
    size_t bis;
    size_t newt;
};

std::vector<study_row> grid_study(config cfg) {
    static const double mult[] = { 1.0, 0.5, 0.2, 0.1, 0.05, 0.02, 0.01 };
    std::vector<study_row> rows;
    std::string name;
    for (double m : mult) {
        cfg.x_grid_step = cfg.s * m;
        scene sc = compute(cfg, nullptr);
        name = sc.name;
        rows.push_back({ cfg.x_grid_step, sc.stats.bis_roots, sc.stats.new_roots });
    }
    std::ofstream f("grid_study_" + name + ".csv");
    f << "x_grid_step,bisection_points,newton_points\n";
    for (const auto& r : rows) {
        f << csv_detail::num(r.step) << ',' << r.bis << ',' << r.newt << '\n';
    }
    return rows;
}

// _______________________________________________________________ рисование

void draw_scene(const scene& sc, bool show_bis, bool show_new, bool refit,
                ImVec2 pos, ImVec2 size, sf::IntRect& rect) {
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::Begin("Roots Plot", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar |
                 ImGuiWindowFlags_NoScrollbar);

    rect = sf::IntRect(static_cast<int>(pos.x), static_cast<int>(pos.y),
                       static_cast<int>(size.x), static_cast<int>(size.y));

    const std::string title = sc.name + ":  " + sc.formula + "   [" + sc.params + "]###bif";

    if (ImPlot::BeginPlot(title.c_str(), ImVec2(-1, -1))) {
        ImPlot::SetupAxes("mu", "x");
        if (refit) {
            const double pm = 0.05 * (sc.mu_hi - sc.mu_lo);
            const double px = 0.05 * (sc.x_hi - sc.x_lo);
            ImPlot::SetupAxesLimits(sc.mu_lo - pm, sc.mu_hi + pm,
                                    sc.x_lo - px, sc.x_hi + px, ImPlotCond_Always);
        }

        const auto& d = sc.plot;
        if (show_bis && !d.bis_mu.empty()) {
            const std::string label = "Bisection: " + std::to_string(sc.stats.bis_roots) + " pts###bis";
            ImPlot::PlotScatter(label.c_str(), d.bis_mu.data(), d.bis_x.data(),static_cast<int>(d.bis_mu.size()),ImPlotSpec(ImPlotProp_Marker, ImPlotMarker_Circle,ImPlotProp_MarkerSize, 4.0f));
        }
        if (show_new && !d.new_mu.empty()) {
            const std::string label = "Newton: " + std::to_string(sc.stats.new_roots) + " pts###new";
            ImPlot::PlotScatter(label.c_str(), d.new_mu.data(), d.new_x.data(), static_cast<int>(d.new_mu.size()),ImPlotSpec(ImPlotProp_Marker, ImPlotMarker_Cross,ImPlotProp_MarkerSize, 7.0f));
        }
        ImPlot::EndPlot();
    }
    ImGui::End();
}

// _______________________________________________________________ main

int main(int argc, char** argv) {
    /*if (argc > 1 && std::string(argv[1]) == "--test") {
        return run_tests();
    }*/
    //std::cout << "Working directory: " << std::filesystem::current_path() << '\n';

    std::ifstream in("in.txt");
    if (!in.is_open()) {
        std::cout << "Cannot open " << std::filesystem::absolute("in.txt") << '\n';
        return 1;
    }
    config settings;
    std::string err;
    if (!load(in, settings, err)) {
        std::cout << "Failed to load in.txt: " << err << '\n';
        return 1;
    }

    if (settings.func_type < 1 || settings.func_type > 4 ||
        settings.mu_step <= 0 || settings.x_grid_step <= 0 || settings.s <= 0 ||
        settings.eps_x <= 0 || settings.eps_y <= 0 || settings.h <= 0 || settings.max_iter == 0) {
        std::cout << "Incorrect input data\n";
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode(1300, 680), "Numerical Methods Lab");
    window.setFramerateLimit(60);
    if (!ImGui::SFML::Init(window)) return 1;
    ImPlot::CreateContext();

    config cfg = settings;
    scene sc = recompute(cfg, true);

    bool refit = true;
    bool want_shot = false;
    bool show_bis = true, show_new = true;
    bool light = false, prev_light = false;
    std::deque<std::pair<int, double>> shot_queue;
    std::vector<study_row> study;
    std::string status;
    sf::IntRect plot_rect(0, 0, 1, 1);
    const float panel_w = 340.f;
    const char* names[] = { "square", "cube", "qwadro", "trigon" };

    sf::Clock deltaClock;

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            ImGui::SFML::ProcessEvent(window, event);
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            if (event.type == sf::Event::Resized) {
                window.setView(sf::View(sf::FloatRect(0.f, 0.f,
                    static_cast<float>(event.size.width), static_cast<float>(event.size.height))));
            }
        }
        if (!window.isOpen()) break;

        ImGui::SFML::Update(window, deltaClock.restart());

        if (light != prev_light) {
            if (light) { ImGui::StyleColorsLight(); ImPlot::StyleColorsLight(); }
            else       { ImGui::StyleColorsDark();  ImPlot::StyleColorsDark(); }
            prev_light = light;
        }

        // панель управления
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(panel_w, static_cast<float>(window.getSize().y)));
        ImGui::Begin("Controls", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

        int ftype = cfg.func_type - 1;
        if (ImGui::Combo("function", &ftype, "square\0cube\0qwadro\0trigon\0")) {
            cfg.func_type = ftype + 1;
            sc = recompute(cfg, false);
            refit = true;
        }
        ImGui::InputDouble("x grid step", &cfg.x_grid_step, 0.0, 0.0, "%.4f");
        ImGui::InputDouble("mu step", &cfg.mu_step, 0.0, 0.0, "%.4f");
        if (ImGui::Button("Recompute (writes out.csv)")) {
            if (cfg.x_grid_step > 0 && cfg.mu_step > 0) {
                sc = recompute(cfg, true);
                refit = true;
            } else {
                status = "steps must be > 0";
            }
        }

        ImGui::Separator();
        ImGui::Text("Roots found (summed over all mu):");
        ImGui::Text("  bisection: %d", static_cast<int>(sc.stats.bis_roots));
        ImGui::Text("  newton:    %d", static_cast<int>(sc.stats.new_roots));
        ImGui::Checkbox("show bisection", &show_bis);
        ImGui::Checkbox("show newton", &show_new);
        ImGui::Checkbox("light theme (for report)", &light);

        //ImGui::Separator();
        /*ImGui::Text("Screenshots (plot area only):");
        if (ImGui::Button("Current view")) {
            want_shot = true;
        }
        if (ImGui::Button("This function, 3 steps")) {
            for (double m : { 0.5, 0.1, 0.02 }) shot_queue.push_back({ cfg.func_type, cfg.s * m });
        }
        if (ImGui::Button("ALL functions, 3 steps")) {
            for (int ft = 1; ft <= 4; ++ft)
                for (double m : { 0.5, 0.1, 0.02 }) shot_queue.push_back({ ft, cfg.s * m });
        }*/

        ImGui::Separator();
        if (ImGui::Button("Grid study (this function)")) {
            study = grid_study(cfg);   
            status = std::string("saved grid_study_") + names[cfg.func_type - 1] + ".csv";
        }
        if (!study.empty() && ImGui::BeginTable("study", 3, ImGuiTableFlags_Borders)) {
            ImGui::TableSetupColumn("x step");
            ImGui::TableSetupColumn("bisect");
            ImGui::TableSetupColumn("newton");
            ImGui::TableHeadersRow();
            for (const auto& r : study) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("%.4f", r.step);
                ImGui::TableSetColumnIndex(1); ImGui::Text("%d", static_cast<int>(r.bis));
                ImGui::TableSetColumnIndex(2); ImGui::Text("%d", static_cast<int>(r.newt));
            }
            ImGui::EndTable();
        }
        if (!status.empty()) {
            ImGui::Separator();
            ImGui::TextWrapped("%s", status.c_str());
        }
        ImGui::End();

        // график
        draw_scene(sc, show_bis, show_new, refit,
                   ImVec2(panel_w, 0),
                   ImVec2(static_cast<float>(window.getSize().x) - panel_w,
                          static_cast<float>(window.getSize().y)),
                   plot_rect);
        refit = false;

        window.clear(light ? sf::Color(250, 250, 250) : sf::Color(30, 30, 34));
        ImGui::SFML::Render(window);

        /*if (want_shot) {
            const std::string name = shot_name(sc);
            status = save_screenshot(window, plot_rect, name) ? "saved " + name : "screenshot failed";
            want_shot = false;
        }*/

        window.display();
    }

    ImPlot::DestroyContext();
    ImGui::SFML::Shutdown();
    return 0;
}