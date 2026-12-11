#include <gui/menustrollerweight_screen/MenuStrollerWeightView.hpp>
#include <gui/menustrollerweight_screen/MenuStrollerWeightPresenter.hpp>

MenuStrollerWeightPresenter::MenuStrollerWeightPresenter(MenuStrollerWeightView& v)
    : view(v)
{
}

void MenuStrollerWeightPresenter::activate()
{
    model->resetIdleTimer();
    view.setGpsFix(model->hasGpsFix());
    view.setAccessoryStatus(model->getAccessoryState(), "");

    const Stroller::Setup& s = model->getSettings().stroller;
    const Stroller::Weight w = model->strollerWeight();
    view.setList(w, Stroller::weightMax(w), Stroller::weightOf(s, w), s.inPounds);
}

void MenuStrollerWeightPresenter::deactivate()
{
}

void MenuStrollerWeightPresenter::onGpsFix(bool acquired)
{
    view.setGpsFix(acquired);
}

void MenuStrollerWeightPresenter::onAccessoryStatus(uint8_t state, const char* name)
{
    view.setAccessoryStatus(state, name);
}

void MenuStrollerWeightPresenter::save(uint16_t value)
{
    Stroller::Setup s = model->getSettings().stroller;
    Stroller::setWeight(s, model->strollerWeight(), value);
    model->saveStroller(s);
}
