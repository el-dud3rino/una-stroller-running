#include <gui/menustroller_screen/MenuStrollerView.hpp>
#include <gui/menustroller_screen/MenuStrollerPresenter.hpp>

MenuStrollerPresenter::MenuStrollerPresenter(MenuStrollerView& v)
    : view(v)
{
}

void MenuStrollerPresenter::activate()
{
    model->resetIdleTimer();
    view.setPositionId(model->menu().settings.stroller.get());
    view.setGpsFix(model->hasGpsFix());
    view.setAccessoryStatus(model->getAccessoryState(), "");
    view.refresh();
}

void MenuStrollerPresenter::deactivate()
{
    model->menu().settings.stroller.set(view.getPositionId());
}

void MenuStrollerPresenter::onGpsFix(bool acquired)
{
    view.setGpsFix(acquired);
}

void MenuStrollerPresenter::onAccessoryStatus(uint8_t state, const char* name)
{
    view.setAccessoryStatus(state, name);
}
