#include <gui/menustrollerweight_screen/MenuStrollerWeightView.hpp>

MenuStrollerWeightView::MenuStrollerWeightView() :
    mUpdateItemCb(this, &MenuStrollerWeightView::updateItem),
    mUpdateCenterItemCb(this, &MenuStrollerWeightView::updateCenterItem)
{
}

void MenuStrollerWeightView::setupScreen()
{
    MenuStrollerWeightViewBase::setupScreen();

    menuLayout.setAnimationSteps(App::Config::kMenuAnimationSteps);
    menuLayout.setUpdateItemCallback(mUpdateItemCb);
    menuLayout.setUpdateCenterItemCallback(mUpdateCenterItemCb);
    menuLayout.setNumberOfItems(mRows);

    menuLayout.showSensorRow(true);
    setGpsFix(mGpsFix);

    menuLayout.invalidate();
}

void MenuStrollerWeightView::tearDownScreen()
{
    MenuStrollerWeightViewBase::tearDownScreen();
}

void MenuStrollerWeightView::setGpsFix(bool state)
{
    mGpsFix = state;
    menuLayout.setGps(state);
}

void MenuStrollerWeightView::setAccessoryStatus(uint8_t state, const char* /*name*/)
{
    menuLayout.setHr(state);
}

void MenuStrollerWeightView::setList(Stroller::Weight weight, uint16_t max, uint16_t value, bool inPounds)
{
    switch (weight) {
    case Stroller::Weight::Child: menuLayout.setTitle("CHILD"); break;
    case Stroller::Weight::Extra: menuLayout.setTitle("EXTRA LOAD"); break;
    default:                      menuLayout.setTitle("STROLLER"); break;
    }
    mInPounds = inPounds;
    mRows     = static_cast<int16_t>(max + 1u);
    menuLayout.setNumberOfItems(mRows);
    menuLayout.selectItem(value <= max ? value : max);
    menuLayout.invalidate();
}

void MenuStrollerWeightView::formatItem(touchgfx::Unicode::UnicodeChar* buf, int16_t index)
{
    // touchgfx's snprintf takes "%s" as a UnicodeChar string: the unit goes
    // in the format instead.
    Unicode::snprintf(buf, kBuffSize, mInPounds ? "%u lb" : "%u kg", static_cast<unsigned>(index));
}

void MenuStrollerWeightView::updateItem(MainMenuItem& item, int16_t index)
{
    if (index < 0 || index >= mRows) return;

    formatItem(mItemBuff, index);

    MenuItemConfig cfg;
    cfg.msgText = mItemBuff;
    item.apply(cfg);
}

void MenuStrollerWeightView::updateCenterItem(MainMenuCenterItem& item, int16_t index)
{
    if (index < 0 || index >= mRows) return;

    formatItem(mMainBuff, index);

    MenuItemConfig cfg;
    cfg.msgText = mMainBuff;
    item.apply(cfg);
}

void MenuStrollerWeightView::handleKeyEvent(uint8_t key)
{
    if (key == SDK::GUI::Button::L1) {
        menuLayout.selectPrev();
    }

    if (key == SDK::GUI::Button::L2) {
        menuLayout.selectNext();
    }

    if (key == SDK::GUI::Button::R1) {
        presenter->save(menuLayout.getSelectedItem());
        application().gotoMenuStrollerScreenNoTransition();
    }

    if (key == SDK::GUI::Button::R2) {
        application().gotoMenuStrollerScreenNoTransition();
    }
}
