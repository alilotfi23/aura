#include "bubble_slider.h"

#include <QSlider>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStyleOptionSlider>
#include <QStyle>
#include <QSignalBlocker>
#include <algorithm>

namespace careueyes::ui {

BubbleSlider::BubbleSlider(int minValue, int maxValue, int initialValue,
                            QString leftLabel, QString rightLabel,
                            std::function<QString(int)> formatter,
                            QWidget* parent)
    : QWidget(parent), formatter_(std::move(formatter)) {

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);

    // Row reserved for the floating bubble (and optional reset link).
    auto* bubbleRow = new QWidget(this);
    bubbleRow->setFixedHeight(28);
    root->addWidget(bubbleRow);

    bubble_ = new QLabel(bubbleRow);
    bubble_->setObjectName("bubbleLabel");
    bubble_->setAlignment(Qt::AlignCenter);
    bubble_->setFixedHeight(24);

    resetLink_ = new QLabel(bubbleRow);
    resetLink_->setObjectName("resetLink");
    resetLink_->setText("<a href='#'>Reset</a>");
    resetLink_->setTextInteractionFlags(Qt::TextBrowserInteraction);
    resetLink_->setCursor(Qt::PointingHandCursor);
    resetLink_->move(bubbleRow->width() - 40, 4);
    resetLink_->hide();
    connect(resetLink_, &QLabel::linkActivated, this, [this](const QString&) {
        emit resetRequested();
    });

    slider_ = new QSlider(Qt::Horizontal, this);
    slider_->setMinimum(minValue);
    slider_->setMaximum(maxValue);
    slider_->setValue(initialValue);
    slider_->setObjectName("bubbleSlider");
    root->addWidget(slider_);

    auto* labelsRow = new QHBoxLayout();
    auto* leftLbl = new QLabel(leftLabel, this);
    auto* rightLbl = new QLabel(rightLabel, this);
    leftLbl->setObjectName("sliderEndLabel");
    rightLbl->setObjectName("sliderEndLabel");
    rightLbl->setAlignment(Qt::AlignRight);
    labelsRow->addWidget(leftLbl);
    labelsRow->addWidget(rightLbl);
    root->addLayout(labelsRow);

    connect(slider_, &QSlider::valueChanged, this, [this](int v) {
        bubble_->setText(formatter_(v));
        repositionBubble();
        emit valueChanged(v);
    });

    bubble_->setText(formatter_(initialValue));
}

int BubbleSlider::value() const {
    return slider_->value();
}

void BubbleSlider::setValue(int v) {
    slider_->setValue(v);
}

void BubbleSlider::setValueSilently(int v) {
    const QSignalBlocker blocker(slider_);
    slider_->setValue(v);
    bubble_->setText(formatter_(v));
    repositionBubble();
}

void BubbleSlider::enableResetLink(bool enabled) {
    resetLink_->setVisible(enabled);
}

void BubbleSlider::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    repositionBubble();
}

void BubbleSlider::repositionBubble() {
    // Compute the handle's center x-coordinate within the slider using
    // the style's own subControlRect, so the bubble tracks the actual
    // rendered handle position (not a naive linear guess).
    // QSlider::initStyleOption() is protected, so build the option struct
    // ourselves with the fields subControlRect() actually needs.
    QStyleOptionSlider opt;
    opt.initFrom(slider_);
    opt.orientation = slider_->orientation();
    opt.minimum = slider_->minimum();
    opt.maximum = slider_->maximum();
    opt.sliderPosition = slider_->sliderPosition();
    opt.sliderValue = slider_->value();
    opt.singleStep = slider_->singleStep();
    opt.pageStep = slider_->pageStep();
    opt.upsideDown = !slider_->invertedAppearance();
    opt.subControls = QStyle::SC_SliderHandle;

    QRect handleRect = slider_->style()->subControlRect(
        QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, slider_);

    int handleCenterX = slider_->x() + handleRect.center().x();

    bubble_->adjustSize();
    int bubbleWidth = std::max(bubble_->width() + 16, 48);
    bubble_->setFixedWidth(bubbleWidth);

    int bubbleX = handleCenterX - bubbleWidth / 2;
    bubbleX = std::max(0, std::min(bubbleX, width() - bubbleWidth));
    bubble_->move(bubbleX, 2);

    if (resetLink_) {
        resetLink_->move(width() - resetLink_->sizeHint().width(), 6);
    }
}

} // namespace careueyes::ui
