#ifndef MENUSTROLLERPRESENTER_HPP
#define MENUSTROLLERPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class MenuStrollerView;

/// Settings > Stroller. Saves each change as it is made.
class MenuStrollerPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    MenuStrollerPresenter(MenuStrollerView& v);

    virtual void activate();
    virtual void deactivate();

    virtual ~MenuStrollerPresenter() {}

    virtual void onIdleTimeout() override { model->exitApp(); }
    virtual void onGpsFix(bool acquired) override;
    virtual void onAccessoryStatus(uint8_t state, const char* name) override;

    const Stroller::Setup& setup() const { return model->getSettings().stroller; }
    void save(const Stroller::Setup& setup) { model->saveStroller(setup); }
    /// Open the weight list on @p w.
    void editWeight(Stroller::Weight w) { model->setStrollerWeight(w); }

private:
    MenuStrollerPresenter();

    MenuStrollerView& view;
};

#endif // MENUSTROLLERPRESENTER_HPP
