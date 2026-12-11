#ifndef MENUSTROLLERVIEW_HPP
#define MENUSTROLLERVIEW_HPP

#include <gui_generated/menustroller_screen/MenuStrollerViewBase.hpp>
#include <gui/menustroller_screen/MenuStrollerPresenter.hpp>
#include <gui/containers/MenuItemConfig.hpp>

/**
 * Settings > Stroller:
 *   Stroller   on / off (toggle)
 *   Stroller wt 25 lb   -> the weight list
 *   Child      25 lb    -> the weight list
 *   Extra load  0 lb    -> the weight list
 *   Surface    Road     (R1 cycles Road, Gravel, Trail)
 *
 * The weights are also the phone's configuration fields; a change here is
 * written back to the same file. Their unit is the phone's choice.
 */
class MenuStrollerView : public MenuStrollerViewBase
{
public:
    MenuStrollerView();
    virtual ~MenuStrollerView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void setGpsFix(bool state);
    void setAccessoryStatus(uint8_t state, const char* name);
    void setPositionId(uint16_t id);
    uint16_t getPositionId();
    /// Show the settings as they are now.
    void refresh();

protected:
    using Menu = App::MenuNav::Root::Settings::Stroller;

    bool mGpsFix = false;
    char mTips[Menu::ID_COUNT][12] {};

    touchgfx::Callback<MenuStrollerView, MainMenuItem&, int16_t>       mUpdateItemCb;
    touchgfx::Callback<MenuStrollerView, MainMenuCenterItem&, int16_t> mUpdateCenterItemCb;

    void config(MenuItemConfig& cfg, int16_t index, bool center) const;
    void updateItem(MainMenuItem& item, int16_t index);
    void updateCenterItem(MainMenuCenterItem& item, int16_t index);

    virtual void handleKeyEvent(uint8_t key) override;
};

#endif // MENUSTROLLERVIEW_HPP
