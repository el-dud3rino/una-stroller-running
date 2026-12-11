#ifndef MENUSTROLLERWEIGHTPRESENTER_HPP
#define MENUSTROLLERWEIGHTPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class MenuStrollerWeightView;

/// The weight Model::strollerWeight() names, picked from a list.
class MenuStrollerWeightPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    MenuStrollerWeightPresenter(MenuStrollerWeightView& v);

    virtual void activate();
    virtual void deactivate();

    virtual ~MenuStrollerWeightPresenter() {}

    virtual void onIdleTimeout() override { model->exitApp(); }
    virtual void onGpsFix(bool acquired) override;
    virtual void onAccessoryStatus(uint8_t state, const char* name) override;

    void save(uint16_t value);

private:
    MenuStrollerWeightPresenter();

    MenuStrollerWeightView& view;
};

#endif // MENUSTROLLERWEIGHTPRESENTER_HPP
