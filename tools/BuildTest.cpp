// YFAD_DEV=build: uses Build Level through the real menu, then plays decorated levels.
#include "../src/MusicSelector.hpp"
#include "Bot.hpp"
#include "BuildPopup.hpp"
#include "DecoratorPopup.hpp"
#include <Geode/Geode.hpp>
#include <fstream>
using namespace geode::prelude;
using namespace yfad;

std::string devOut();
void devScreenshot(std::string const& name);

namespace {
    class BuildTest : public CCNode {
        std::ofstream m_out;
        int m_failed = 0, m_at = 0, m_shot = 0;
        size_t m_built = 0;
        Ref<DecoratorPopup> m_menu;
        std::vector<BotRun> m_runs;
        std::vector<BuildResult> m_levels;

        void note(std::string const& s) { m_out << s << std::endl; }
        void check(bool ok, std::string const& what) { note((ok ? "ok    " : "FAIL  ") + what); m_failed += !ok; }
        void later(SEL_SCHEDULE fn, float delay) { CCScheduler::get()->scheduleSelector(fn, this, delay, 0, 0.f, false); }
        LevelEditorLayer* layer() { return LevelEditorLayer::get(); }
        CCNode* find(char const* id) { return CCDirector::get()->getRunningScene()->getChildByIDRecursive(id); }
        bool press(CCNode* in, char const* id) {
            auto item = in ? typeinfo_cast<CCMenuItem*>(in->getChildByIDRecursive(id)) : nullptr;
            check(item, std::string("menu has ") + id);
            if (item) item->activate();
            return item;
        }
        void view(float x, float y, float scale) {
            layer()->m_objectLayer->setScale(scale);
            layer()->m_objectLayer->setPosition({-x * scale, -y * scale + 30});
        }
        static BuildConfig config(int seed, int difficulty, int seconds) {
            BuildConfig c;
            c.seed = seed;
            c.difficulty = static_cast<Difficulty>(difficulty);
            c.seconds = seconds;
            return c;
        }

        bool m_tested = false;

    public:
        static BuildTest* get() { static BuildTest* t = [] { auto n = new BuildTest; n->init(); return n; }(); return t; }

        void begin(float) {
            m_out.open(devOut() + "/build.txt");
            auto level = GameLevelManager::get()->createNewLevel();
            level->m_levelName = "YFAD build";
            CCDirector::get()->replaceScene(LevelEditorLayer::scene(level, false));
            later(schedule_selector(BuildTest::menu), 1.5f);
        }
        void menu(float) {
            buildOptions() = {};
            buildOptions().seconds = 30;
            m_menu = DecoratorPopup::open(layer());
            later(schedule_selector(BuildTest::menuShot), 0.6f);
        }
        void menuShot(float) {
            devScreenshot("build_menu");
            press(m_menu, "build-level");
            later(schedule_selector(BuildTest::popup), 0.6f);
        }
        void popup(float) {
            devScreenshot("build_popup");
            auto popup = find("yf.auto-decorator/build-popup");
            check(popup, "Build Level opens the difficulty buttons");
            for (int i = 0; i < kDifficultyCount; ++i) {
                if (i != 9) check(popup && popup->getChildByIDRecursive(fmt::format("difficulty-{}", i)), fmt::format("button for {}", kDifficultyNames[i]));
            }
            press(popup, "longer");
            check(buildOptions().seconds == 60, "longer changes the length");
            press(popup, "shorter");
            check(buildOptions().seconds == 30, "shorter changes it back");
            press(popup, "difficulty-9");
            later(schedule_selector(BuildTest::built), 5.f);
        }
        void built(float) {
            devScreenshot("build_done");
            m_built = editor::findBuilt(layer()).size();
            auto decoration = editor::findGenerated(layer()).size();
            check(m_built > 100 && decoration > 500, fmt::format("button builds and decorates: {} + {} objects", m_built, decoration));
            check(m_built + decoration == layer()->m_objects->count(), "nothing else was placed");
            check(!find("yf.auto-decorator/build-popup"), "the buttons close after building");
            auto level = layer()->m_level;
            check(level->m_audioTrack >= 13 && level->m_songID == 0, fmt::format("extreme demon got music: {} {}", level->m_audioTrack, std::string(LevelTools::getAudioTitle(level->m_audioTrack))));
            for (int t = 0; t < 21; ++t) note(fmt::format("  track {} = {}", t, std::string(LevelTools::getAudioTitle(t))));
            for (int t = 0; t < 21; ++t) {
                level->m_audioTrack = t;
                auto m = music::beatOf(layer());
                check(m.found(), fmt::format("beat of {}: {:.2f} bpm, first bar {:.3f}, confidence {:.2f}, {} bars", std::string(LevelTools::getAudioTitle(t)), m.bpm(), m.offset, m.confidence, m.energy.size()));
            }
            level->m_audioTrack = 19;
            devScreenshot("music");
            m_menu->removeFromParent();
            m_menu = nullptr;

            check(editor::undoGeneration(layer()).isOk() && editor::findBuilt(layer()).size() == m_built, "undoing the decoration keeps the level");
            layer()->undoLastAction();
            check(layer()->m_objects->count() == 0, "the editor's undo removes the built level");
            layer()->redoLastAction();
            check(editor::findBuilt(layer()).size() == m_built, "redo brings it back");

            auto again = editor::buildLevel(layer(), config(5, 1, 30));
            check(again.isOk() && layer()->m_objects->count() == again.unwrap().objects.size(), "building again replaces the old level");
            layer()->createObjectsFromString("1,1,2,-200,3,15;", true, true);
            auto refused = editor::buildLevel(layer(), config(6, 1, 30));
            check(refused.isErr(), "a level with own blocks is refused: " + (refused.isErr() ? refused.unwrapErr() : ""));
            auto removed = editor::removeBuilt(layer());
            check(removed.isOk() && layer()->m_objects->count() == 1, "Remove Level keeps own objects");
            layer()->removeObject(static_cast<GameObject*>(layer()->m_objects->objectAtIndex(0)), true);
            later(schedule_selector(BuildTest::next), 0.2f);
        }

        // Decorated levels, for screenshots and to play
        void next(float) {
            constexpr std::array difficulties {9};
            constexpr std::array styles {5};
            if (m_at >= static_cast<int>(difficulties.size())) {
                if (!m_tested) {
                    m_tested = true;
                    layer()->m_editorUI->onPlaytest(nullptr);
                    return later(schedule_selector(BuildTest::next), 1.5f);
                }
                std::string playing = FMODAudioEngine::sharedEngine()->getActiveMusic(0), wanted = LevelTools::getAudioFileName(layer()->m_level->m_audioTrack);
                check(playing.find(wanted) != std::string::npos, fmt::format("the playtest plays the chosen song: {} / {}", playing, wanted));
                layer()->m_editorUI->onStopPlaytest(nullptr);
                botPlay(m_runs, [this](size_t i, BotResult const& r) {
                    check(r.completed, fmt::format("decorated level {} played to the end: x {} of {}, killer {}", i, r.x, m_levels[i].endX, r.killer) + (r.died ? " DIED" : ""));
                }, [this] {
                    note(fmt::format("DONE, {} failed", m_failed));
                    std::ofstream(devOut() + "/done.txt") << "ok";
                    TerminateProcess(GetCurrentProcess(), 0);
                });
                return;
            }
            auto level = editor::buildLevel(layer(), config(40 + m_at, difficulties[m_at], 30));
            check(level.isOk(), fmt::format("built difficulty {}", difficulties[m_at]) + (level.isErr() ? level.unwrapErr() : ""));
            if (level.isErr()) { ++m_at; return later(schedule_selector(BuildTest::next), 0.1f); }
            m_levels.push_back(level.unwrap());
            GenerationJob::start(layer(), GenerationConfig::forStyle(styles[m_at]), nullptr, [this](JobResult const& r) {
                check(r.ok() && r.placed > 500, fmt::format("decorated with {} objects {}", r.placed, r.error));
                m_shot = 0;
                view(0, 0, 0.45f);
                later(schedule_selector(BuildTest::shot), 0.15f);
            });
        }
        void shot(float) {
            layer()->m_editorUI->setVisible(false);
            devScreenshot(fmt::format("built_{}_{}", m_at, m_shot));
            if (++m_shot < 6) {
                view(m_shot * 1250.f, 0, 0.45f);
                return later(schedule_selector(BuildTest::again), 0.05f);
            }
            BotRun run;
            run.level = layer()->getLevelString();
            run.shots = true;
            run.track = layer()->m_level->m_audioTrack;
            run.input = [this, i = m_at, next = size_t {0}, down = false](BotStep const& s) mutable {
                auto const& plan = m_levels[i].solution;
                while (next < plan.size() && plan[next].x <= s.x + 0.01f) down = plan[next++].down;
                return down;
            };
            m_runs.push_back(std::move(run));
            ++m_at;
            later(schedule_selector(BuildTest::next), 0.05f);
        }
        void again(float) { later(schedule_selector(BuildTest::shot), 0.15f); }
    };
}

void devBuildTest() { CCScheduler::get()->scheduleSelector(schedule_selector(BuildTest::begin), BuildTest::get(), 2.f, 0, 0.f, false); }
