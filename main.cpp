#include "SortingEngine.h"
#include "DataLoader.h"
#include "Visualizer.h"
#include "AnimatedSorter.h"
#include "HUD.h"
#include <string>
#include <vector>
#include <functional>
#include <SFML/Graphics.hpp>

struct AlgoInfo {
    std::string name;
    bool stable;
    std::function<Metrics(std::vector<int>&)> benchFn;
};

int main(int argc, char* argv[]) {
    std::string path = (argc > 1) ? argv[1] : "data.csv";

    auto original = loadCSV(path);
    if (original.empty()) return 1;

    // Algorithm table
    const AlgoInfo algos[3] = {
        {"QUICK SORT", false, SortingEngine::quickSort},
        {"MERGE SORT", true,  SortingEngine::mergeSort},
        {"HEAP SORT",  false, SortingEngine::heapSort},
    };

    // ── SFML Window ────────────────────────────────────────────────────
    sf::RenderWindow window(sf::VideoMode(1024, 640), "Smart Sorting Studio",
                            sf::Style::Close | sf::Style::Titlebar);
    window.setFramerateLimit(60);

    Visualizer viz;
    viz.setData(original);

    AnimatedSorter sorter(window, viz);
    sorter.setDelay(30);

    // ── HUD ────────────────────────────────────────────────────────────
    HUD hud;
    hud.load("sansation.ttf");
    hud.setElementCount(static_cast<int>(original.size()));
    hud.setSpeed(sorter.getDelay());
    hud.setAlgorithm(algos[0].name);
    hud.setStatus("READY");
    sorter.setHUD(&hud);

    int selectedAlgo = 0;
    bool sorting = false;

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            else if (event.type == sf::Event::KeyPressed && !sorting) {
                // ── Algorithm selection ─────────────────────────────────
                if (event.key.code == sf::Keyboard::Num1) {
                    selectedAlgo = 0;
                    hud.setAlgorithm(algos[0].name);
                    hud.setStatus("READY");
                    hud.clearMetrics();
                    hud.clearComparison();
                }
                else if (event.key.code == sf::Keyboard::Num2) {
                    selectedAlgo = 1;
                    hud.setAlgorithm(algos[1].name);
                    hud.setStatus("READY");
                    hud.clearMetrics();
                    hud.clearComparison();
                }
                else if (event.key.code == sf::Keyboard::Num3) {
                    selectedAlgo = 2;
                    hud.setAlgorithm(algos[2].name);
                    hud.setStatus("READY");
                    hud.clearMetrics();
                    hud.clearComparison();
                }
                // ── ENTER to start single sort ─────────────────────────
                else if (event.key.code == sf::Keyboard::Enter ||
                         event.key.code == sf::Keyboard::Return) {
                    sorting = true;
                    viz.setData(original);
                    viz.clearHighlights();
                    hud.clearMetrics();
                    hud.clearComparison();
                    hud.setStatus("SORTING...");

                    window.clear(sf::Color(18, 18, 28));
                    viz.draw(window);
                    hud.draw(window);
                    window.display();

                    auto benchCopy = original;
                    Metrics m = algos[selectedAlgo].benchFn(benchCopy);

                    if (selectedAlgo == 0)      sorter.quickSort();
                    else if (selectedAlgo == 1) sorter.mergeSort();
                    else                        sorter.heapSort();

                    if (!sorter.wasCancelled()) {
                        hud.setStatus("DONE");
                        hud.setMetrics(m.timeMs, m.comps, m.swaps,
                                       algos[selectedAlgo].stable);
                    } else {
                        hud.setStatus("CANCELLED");
                    }
                    sorting = false;
                }
                // ── [C] Compare all algorithms ─────────────────────────
                else if (event.key.code == sf::Keyboard::C) {
                    sorting = true;
                    hud.clearMetrics();
                    hud.clearComparison();
                    hud.setStatus("COMPARING...");

                    window.clear(sf::Color(18, 18, 28));
                    viz.draw(window);
                    hud.draw(window);
                    window.display();

                    // Benchmark all algorithms on copies of the same data
                    std::vector<CompResult> compResults;
                    double bestTime = 1e18;
                    int bestIdx = 0;

                    for (int i = 0; i < 3; ++i) {
                        auto copy = original;
                        Metrics m = algos[i].benchFn(copy);
                        compResults.push_back({
                            algos[i].name, m.timeMs, m.comps, m.swaps,
                            algos[i].stable, false
                        });
                        if (m.timeMs < bestTime) {
                            bestTime = m.timeMs;
                            bestIdx = i;
                        }
                    }
                    compResults[bestIdx].fastest = true;

                    hud.setStatus("DONE");
                    hud.setComparisonResults(compResults);
                    sorting = false;
                }
                // ── Reset ──────────────────────────────────────────────
                else if (event.key.code == sf::Keyboard::R) {
                    viz.setData(original);
                    viz.clearHighlights();
                    hud.setStatus("READY");
                    hud.clearMetrics();
                    hud.clearComparison();
                }
                // ── Speed controls ─────────────────────────────────────
                else if (event.key.code == sf::Keyboard::Equal) {
                    int d = sorter.getDelay() - 5;
                    sorter.setDelay(d < 1 ? 1 : d);
                    hud.setSpeed(sorter.getDelay());
                }
                else if (event.key.code == sf::Keyboard::Hyphen) {
                    sorter.setDelay(sorter.getDelay() + 5);
                    hud.setSpeed(sorter.getDelay());
                }
            }
        }

        window.clear(sf::Color(18, 18, 28));
        viz.draw(window);
        hud.draw(window);
        window.display();
    }

    return 0;
}
