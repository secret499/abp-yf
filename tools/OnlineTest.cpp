// YFAD_DEV=online : tries the menu in the main menu against the real repository.
// Needs a dev key in the test copy for the dev menu.
// YFAD_DEV=keys : makes and uses keys of every rank, with a test server.
// YFAD_DEV=update : presses Update and stops when the new file is in place.
#include "../src/ModMenu.hpp"
#include <fstream>
using namespace geode::prelude;
using namespace yfad;
std::string devOut();
void devScreenshot(std::string const& name);

namespace {
    class OnlineTest : public CCNode {
        std::ofstream m_out;
        int m_failed = 0;
        size_t m_step = 0;
        std::vector<std::function<void()>> m_steps;
        Ref<ModMenu> m_menu;
        std::string m_devKey, m_betaKey, m_devId, m_betaId;

        void check(bool ok, std::string const& text) { m_out << (ok ? "ok    " : "FAIL  ") << text << std::endl; if (!ok) ++m_failed; }
        // A selector cannot plan itself again while it runs, so there are two.
        bool m_odd = false;
        void later(float t) { m_odd = !m_odd; CCScheduler::get()->scheduleSelector(m_odd ? schedule_selector(OnlineTest::next) : schedule_selector(OnlineTest::again), this, t, 0, 0.f, false); }
        void again(float t) { next(t); }
        void next(float) {
            if (m_step < m_steps.size()) return m_steps[m_step++]();
            m_out << "DONE, " << m_failed << " failed" << std::endl;
            std::ofstream(devOut() + "/done.txt") << "ok";
            TerminateProcess(GetCurrentProcess(), 0);
        }
        void press(CCNode* in, char const* id) {
            auto item = in ? typeinfo_cast<CCMenuItem*>(in->getChildByIDRecursive(id)) : nullptr;
            check(item, std::string("button ") + id);
            if (item) item->activate();
        }
        CCNode* find(char const* id) { return CCDirector::get()->getRunningScene()->getChildByIDRecursive(id); }
        online::Done expect(bool good, std::string text, std::function<void(std::string)> then = nullptr) {
            return [=, this](Result<std::string> r) {
                check(r.isOk() == good, text + ": " + (r.isOk() ? (then ? "ok" : r.unwrap()) : r.unwrapErr()));
                if (r.isOk() && then) then(r.unwrap());
                later(0.3f);
            };
        }

    public:
        static OnlineTest* get() { static auto t = [] { auto n = new OnlineTest; n->init(); return n; }(); return t; }
        void begin(float) {
            m_out.open(devOut() + "/online.txt");
            using namespace online;
            if (std::string(std::getenv("YFAD_DEV")) == "leave") {  // needs a beta version
                m_steps = {
                    [this] { m_menu = ModMenu::open(); later(4.f); },
                    [this] { devScreenshot("leave_menu"); press(find("yf.auto-decorator/mod-menu"), "leave-beta"); later(0.6f); },
                    [this] { devScreenshot("leave_ask"); if (auto p = CCDirector::get()->getRunningScene()->getChildByType<FLAlertLayer>(-1)) static_cast<CCMenuItem*>(p->m_button2->getParent())->activate(); later(8.f); },
                    [this] { devScreenshot("leave_done"); check(restartNeeded(), "the normal version is in place"); later(0.1f); },
                };
                return later(0.1f);
            }
            if (std::string(std::getenv("YFAD_DEV")) == "update") {
                m_steps = {
                    [this] { checkUpdate([this](auto r) {
                        check(r.isOk() && r.unwrap(), "an update is found: " + (r.isErr() ? r.unwrapErr() : r.unwrap() ? r.unwrap()->version : "none"));
                        later(0.1f); }); },
                    [this] { if (!knownUpdate()) return later(0.1f);
                        auto bad = *knownUpdate(); bad.sha256[0] = bad.sha256[0] == '0' ? '1' : '0'; install(bad, expect(false, "a damaged download is refused")); },
                    [this] { if (!knownUpdate()) return later(0.1f); install(*knownUpdate(), expect(true, "installed")); },
                    [this] { check(restartNeeded(), "waiting for a restart"); later(0.1f); },
                };
                if (std::getenv("YFAD_KEY")) m_steps.push_back([this] { useKey(std::getenv("YFAD_KEY"), expect(true, "use a key made outside the game")); });
                return later(0.1f);
            }
            if (std::string(std::getenv("YFAD_DEV")) == "keys") {  // with YFAD_KEYSERVER, a test server, and YFAD_KEY, a new dev key on it
                _putenv_s("YFAD_PLAYER", "Tester");
                m_steps = {
                    [this] { forgetKey(); makeKey(Rank::Beta, "Bob", expect(false, "a player makes no keys")); },
                    [this] { useKey("DEV-WRONG-WRONG-WRONG-WRONG", expect(false, "wrong key")); },
                    [this] { useKey(std::getenv("YFAD_KEY"), expect(true, "claim and use a dev key")); },
                    [this] { check(rank() == Rank::Dev, "rank is dev"); makeKey(Rank::Beta, "", expect(false, "a beta key needs a player")); },
                    [this] { m_menu = ModMenu::open(); DevMenu::open(); later(2.f); },
                    [this] { press(find("yf.auto-decorator/dev-menu"), "tab-keys"); later(2.f); },
                    [this] { if (auto i = typeinfo_cast<TextInput*>(find("player-input"))) i->setString("Tester"); devScreenshot("keys_dev"); press(find("yf.auto-decorator/dev-menu"), "new-admin-key"); later(2.f); },
                    [this] { m_betaKey = clipboard::read(); check(m_betaKey.starts_with("ADMIN-") && keyLabel(keys().back().id) == "Tester", "the button makes an admin key"); m_devId = keys().back().id; later(0.1f); },
                    [this] { useKey(m_betaKey, expect(true, "use the admin key")); },
                    [this] { check(rank() == Rank::Admin && rank() > Rank::Beta, "rank is admin"); makeKey(Rank::Admin, "Bob", expect(false, "an admin makes no admin key")); },
                    [this] { makeKey(Rank::Dev, "", expect(false, "nor a dev key")); },
                    [this] { for (auto id : {"yf.auto-decorator/dev-menu", "yf.auto-decorator/mod-menu"}) if (auto p = find(id)) p->removeFromParent();
                        if (auto a = CCDirector::get()->getRunningScene()->getChildByType<FLAlertLayer>(-1)) a->removeFromParent();
                        m_menu = ModMenu::open(); later(2.5f); },
                    [this] { devScreenshot("keys_menu"); DevMenu::open(); later(2.f); },
                    [this] { if (auto i = typeinfo_cast<TextInput*>(find("player-input"))) i->setString("Friend"); press(find("yf.auto-decorator/dev-menu"), "new-beta-key"); later(2.f); },
                    [this] { m_betaKey = clipboard::read(); m_betaId = keys().back().id; check(m_betaKey.starts_with("BETA-") && ownKeys().size() == 1, "an admin makes a beta key and sees only that one");
                        if (auto a = CCDirector::get()->getRunningScene()->getChildByType<FLAlertLayer>(-1)) a->removeFromParent(); later(0.5f); },
                    [this] { devScreenshot("keys_admin"); check(!find("new-dev-key") && !find("tab-features"), "an admin has no buttons of a dev"); setKeyEnabled("222c4bc5", false, expect(false, "switch off a key of another")); },
                    [this] { _putenv_s("YFAD_PLAYER", "Other"); check(rank() == Rank::Player, "an admin key is for one player"); useKey(m_betaKey, expect(false, "a beta key of another player")); },
                    [this] { _putenv_s("YFAD_PLAYER", "Friend"); useKey(m_betaKey, expect(true, "the player uses the beta key")); },
                    [this] { check(rank() == Rank::Beta, "rank is beta"); useKey(std::getenv("YFAD_KEY"), expect(true, "the dev key works again on this device")); },
                    [this] { setKeyEnabled(m_betaId, false, expect(true, "a dev switches off the beta key")); },
                    [this] { useKey(m_betaKey, expect(false, "a key that is off")); },
                    [this] { forgetKey(); later(0.1f); },
                };
                return later(1.f);
            }
            m_steps = {
                [this] { forgetKey(); devScreenshot("online_main"); check(find("yf.auto-decorator/menu-button"), "red button in the main menu");
                    if (auto b = typeinfo_cast<CCMenuItem*>(find("yf.auto-decorator/menu-button"))) b->activate(); later(2.5f); },
                [this] { devScreenshot("online_menu"); auto menu = find("yf.auto-decorator/mod-menu"); check(menu, "menu opens");
                    check(rank() == Rank::Player && menu && !menu->getChildByIDRecursive("dev-menu"), "a player has no dev menu");
                    check(allowed(Feature::BuildLevel), "players can build levels"); check(!DevMenu::open(), "the dev menu does not open for players");
                    press(menu, "insert-key"); later(0.6f); },
                [this] { devScreenshot("online_key"); useKey("DEV-WRONG-WRONG-WRONG-WRONG", expect(false, "wrong key")); },
                [this] { m_menu = ModMenu::open(); DevMenu::open(); later(2.f); },
                [this] { devScreenshot("online_dev"); press(find("yf.auto-decorator/dev-menu"), "tab-keys"); later(0.4f); },
                [this] { devScreenshot("online_keys"); press(find("yf.auto-decorator/dev-menu"), "tab-feedback"); later(3.f); },
                [this] { devScreenshot("online_feedback"); press(find("yf.auto-decorator/dev-menu"), "read-0"); later(0.6f); },
                [this] { devScreenshot("online_read"); press(find("yf.auto-decorator/dev-menu"), "done-0"); later(5.f); },
                [this] { check(!find("done-0"), "the feedback is off the list"); FeedbackPopup::open(); later(0.6f); },
                [this] { devScreenshot("online_send"); m_out << feedbackUrl("Bug", "It's 100% broken & \"weird\"") << std::endl; later(0.1f); },
            };
            if (std::getenv("YFAD_LOOK")) m_steps.resize(2);  // only look at the menu
            later(1.f);
        }
    };
}
void devOnlineTest() { CCScheduler::get()->scheduleSelector(schedule_selector(OnlineTest::begin), OnlineTest::get(), 3.f, 0, 0.f, false); }
