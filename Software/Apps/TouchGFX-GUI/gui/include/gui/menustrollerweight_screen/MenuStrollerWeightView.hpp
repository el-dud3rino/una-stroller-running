#ifndef MENUSTROLLERWEIGHTVIEW_HPP
#define MENUSTROLLERWEIGHTVIEW_HPP

#include <gui_generated/menustrollerweight_screen/MenuStrollerWeightViewBase.hpp>
#include <gui/menustrollerweight_screen/MenuStrollerWeightPresenter.hpp>
#include <gui/containers/MenuItemConfig.hpp>

/**
 * A stroller weight: a list from 0 to its maximum in whole pounds or
 * kilograms, opening on the current one. R1 saves and goes back to the
 * Stroller menu; R2 goes back without saving. Rows are formatted as they
 * come into view.
 */
class MenuStrollerWeightView : public MenuStrollerWeightViewBase
{
public:
    MenuStrollerWeightView();
    virtual ~MenuStrollerWeightView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void setGpsFix(bool state);
    void setAccessoryStatus(uint8_t state, const char* name);
    /// Rows 0..@p max, opening on @p value.
    void setList(Stroller::Weight weight, uint16_t max, uint16_t value, bool inPounds);

protected:
    static const uint16_t kBuffSize = 10;

    bool    mGpsFix   = false;
    bool    mInPounds = true;
    int16_t mRows     = 1;

    touchgfx::Unicode::UnicodeChar mMainBuff[kBuffSize] {};
    touchgfx::Unicode::UnicodeChar mItemBuff[kBuffSize] {};

    touchgfx::Callback<MenuStrollerWeightView, MainMenuItem&, int16_t>       mUpdateItemCb;
    touchgfx::Callback<MenuStrollerWeightView, MainMenuCenterItem&, int16_t> mUpdateCenterItemCb;

    void formatItem(touchgfx::Unicode::UnicodeChar* buf, int16_t index);
    void updateItem(MainMenuItem& item, int16_t index);
    void updateCenterItem(MainMenuCenterItem& item, int16_t index);

    virtual void handleKeyEvent(uint8_t key) override;
};

#endif // MENUSTROLLERWEIGHTVIEW_HPP
