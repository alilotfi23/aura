#pragma once
//
// sidebar_illustration.h
//
// The decorative purple mountain/tree/moon scene at the bottom of the
// sidebar in the reference mockup. Simplified geometric shapes (triangles
// for mountains/trees, a circle for the moon) rather than a literal
// recreation - the goal is the same layered, gradient-purple "night
// landscape" mood, not pixel-exact linework.
//
#include <QWidget>

namespace careueyes::ui {

class SidebarIllustration : public QWidget {
    Q_OBJECT
public:
    explicit SidebarIllustration(QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

} // namespace careueyes::ui
