#include <gui/menustroller_screen/MenuStrollerView.hpp>

#include <cstdio>

namespace
{
const char* const kSurfaces[Stroller::Setup::kSurfaceCount] = {"Road", "Gravel", "Trail"};

const char* label(int16_t index)
{
    using Menu = App::MenuNav::Root::Settings::Stroller;
    switch (index) {
    case Menu::ID_ON:       return "Stroller";
    case Menu::ID_STROLLER: return "Stroller wt";
    case Menu::ID_CHILD:    return "Child";
    case Menu::ID_EXTRA:    return "Extra load";
    case Menu::ID_SURFACE:  return "Surface";
    default:                return "";
    }
}
} // namespace

MenuStrollerView::MenuStrollerView() :
    mUpdateItemCb(this, &MenuStrollerView::updateItem),
    mUpdateCenterItemCb(this, &MenuStrollerView::updateCenterItem)
{
}

void MenuStrollerView::setupScreen()
{
    MenuStrollerViewBase::setupScreen();

    menuLayout.setAnimationSteps(App::Config::kMenuAnimationSteps);
    menuLayout.setTitle("STROLLER");
    menuLayout.setUpdateItemCallback(mUpdateItemCb);
    menuLayout.setUpdateCenterItemCallback(mUpdateCenterItemCb);
    menuLayout.setNumberOfItems(Menu::ID_COUNT);

    menuLayout.showSensorRow(true);
    setGpsFix(mGpsFix);

    menuLayout.invalidate();
}

void MenuStrollerView::tearDownScreen()
{
    MenuStrollerViewBase::tearDownScreen();
}

void MenuStrollerView::setGpsFix(bool state)
{
    mGpsFix = state;
    menuLayout.setGps(state);
}

void MenuStrollerView::setAccessoryStatus(uint8_t state, const char* /*name*/)
{
    menuLayout.setHr(state);
}

void MenuStrollerView::setPositionId(uint16_t id)
{
    menuLayout.selectItem(id);
}

uint16_t MenuStrollerView::getPositionId()
{
    return menuLayout.getSelectedItem();
}

void MenuStrollerView::refresh()
{
    const Stroller::Setup& s = presenter->setup();
    const char* unit = s.inPounds ? "lb" : "kg";

    std::snprintf(mTips[Menu::ID_ON], sizeof(mTips[0]), "%s", s.enabled ? "On" : "Off");
    std::snprintf(mTips[Menu::ID_STROLLER], sizeof(mTips[0]), "%u %s", static_cast<unsigned>(s.stroller), unit);
    std::snprintf(mTips[Menu::ID_CHILD], sizeof(mTips[0]), "%u %s", static_cast<unsigned>(s.child), unit);
    std::snprintf(mTips[Menu::ID_EXTRA], sizeof(mTips[0]), "%u %s", static_cast<unsigned>(s.extra), unit);
    std::snprintf(mTips[Menu::ID_SURFACE], sizeof(mTips[0]), "%s",
                  kSurfaces[s.surface < Stroller::Setup::kSurfaceCount ? s.surface : 0]);

    menuLayout.invalidate();
}

void MenuStrollerView::config(MenuItemConfig& cfg, int16_t index, bool center) const
{
    if (index < 0 || index >= Menu::ID_COUNT) {
        return;
    }

    cfg.msgChar = label(index);

    if (index == Menu::ID_ON && center) {
        cfg.style       = MenuItemConfig::TOGGLE;
        cfg.toggleState = presenter->setup().enabled;
        return;
    }

    cfg.style   = MenuItemConfig::TIP;
    cfg.tipChar = mTips[index];
    if (!center) {
        cfg.tipColor = SDK::GUI::Color::YELLOW_DARK;
    }
}

void MenuStrollerView::updateItem(MainMenuItem& item, int16_t index)
{
    MenuItemConfig cfg;
    config(cfg, index, false);
    item.apply(cfg);
}

void MenuStrollerView::updateCenterItem(MainMenuCenterItem& item, int16_t index)
{
    MenuItemConfig cfg;
    config(cfg, index, true);
    item.apply(cfg);
}

void MenuStrollerView::handleKeyEvent(uint8_t key)
{
    if (key == SDK::GUI::Button::L1) {
        menuLayout.selectPrev();
    }

    if (key == SDK::GUI::Button::L2) {
        menuLayout.selectNext();
    }

    if (key == SDK::GUI::Button::R1) {
        Stroller::Setup s = presenter->setup();

        switch (menuLayout.getSelectedItem()) {
        case Menu::ID_ON:
            s.enabled = !s.enabled;
            presenter->save(s);
            refresh();
            break;
        case Menu::ID_STROLLER:
            presenter->editWeight(Stroller::Weight::Stroller);
            application().gotoMenuStrollerWeightScreenNoTransition();
            break;
        case Menu::ID_CHILD:
            presenter->editWeight(Stroller::Weight::Child);
            application().gotoMenuStrollerWeightScreenNoTransition();
            break;
        case Menu::ID_EXTRA:
            presenter->editWeight(Stroller::Weight::Extra);
            application().gotoMenuStrollerWeightScreenNoTransition();
            break;
        case Menu::ID_SURFACE:
            s.surface = static_cast<uint8_t>((s.surface + 1u) % Stroller::Setup::kSurfaceCount);
            presenter->save(s);
            refresh();
            break;
        default:
            break;
        }
    }

    if (key == SDK::GUI::Button::R2) {
        application().gotoMenuSettingsScreenNoTransition();
    }
}
