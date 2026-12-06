// SPDX-License-Identifier: GPL-3.0-only
/*
 *  UT MC Launcher - Ubuntu Touch style quick settings panel
 *  Copyright (C) 2026 UT MC Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "UTQuickSettings.h"

#include "Application.h"
#include "ui/MainWindow.h"

#include <QAbstractAnimation>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QScreen>
#include <QSlider>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

UTQuickSettings::UTQuickSettings(QWidget* parent) : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
{
    setObjectName("UTQuickSettings");
    buildUi();
    refreshFromSettings();
    installEventFilter(this);
}

void UTQuickSettings::buildUi()
{
    // Lomiri-style glass strip pinned to the bottom of the screen.
    setStyleSheet(
        "#UTQuickSettings {"
        "  background: rgba(35, 32, 42, 216);"
        "  border-top: 1px solid rgba(255, 255, 255, 40);"
        "}"
        "#UTQuickSettings QLabel { color: #f2f2f7; font-size: 16px; background: transparent; }"
        "#UTQuickSettings QToolButton {"
        "  color: #f2f2f7; background: rgba(255, 255, 255, 26);"
        "  border: none; border-radius: 22px; padding: 10px 18px; font-size: 16px;"
        "}"
        "#UTQuickSettings QToolButton:pressed { background: rgba(232, 120, 40, 160); }"
        "#UTQuickSettings QSlider::groove:horizontal {"
        "  height: 6px; background: rgba(255, 255, 255, 40); border-radius: 3px;"
        "}"
        "#UTQuickSettings QSlider::handle:horizontal {"
        "  width: 28px; height: 28px; margin: -12px 0; border-radius: 14px;"
        "  background: #e87828;"
        "}"
        "#UTQuickSettings QSlider::sub-page:horizontal { background: #e87828; border-radius: 3px; }");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 14, 24, 24);
    layout->setSpacing(10);

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(12);
    m_titleLabel = new QLabel(tr("Швидкі налаштування"), this);
    topRow->addWidget(m_titleLabel);
    topRow->addStretch(1);
    auto* closeBtn = new QToolButton(this);
    closeBtn->setText(tr("✕ Закрити"));
    closeBtn->setCursor(Qt::PointingHandCursor);
    connect(closeBtn, &QToolButton::clicked, this, &QWidget::hide);
    topRow->addWidget(closeBtn);
    layout->addLayout(topRow);

    // RAM row
    auto* ramRow = new QHBoxLayout();
    ramRow->setSpacing(12);
    auto* ramLabel = new QLabel(tr("ОЗУ для гри"), this);
    ramRow->addWidget(ramLabel);
    m_ramSlider = new QSlider(Qt::Horizontal, this);
    m_ramSlider->setRange(512, 8192);
    m_ramSlider->setSingleStep(256);
    m_ramSlider->setPageStep(512);
    m_ramSlider->setCursor(Qt::PointingHandCursor);
    connect(m_ramSlider, &QSlider::valueChanged, this, [this](int v) {
        auto* app = APPLICATION;
        app->settings()->set("MaxMemAlloc", v);
        if (app->settings()->get("MinMemAlloc").toInt() > v)
            app->settings()->set("MinMemAlloc", v);
        m_ramValueLabel->setText(QString::number(v) + " MiB");
    });
    // Commit on release rather than every tick: settings writes are cheap, but
    // this avoids fighting the Min<=Max logic while dragging.
    ramRow->addWidget(m_ramSlider, 1);
    m_ramValueLabel = new QLabel(this);
    ramRow->addWidget(m_ramValueLabel);
    layout->addLayout(ramRow);

    // Fullscreen toggle row
    auto* fsRow = new QHBoxLayout();
    fsRow->setSpacing(12);
    fsRow->addWidget(new QLabel(tr("Повноекранний режим"), this));
    fsRow->addStretch(1);
    auto* fsBtn = new QToolButton(this);
    fsBtn->setCursor(Qt::PointingHandCursor);
    connect(fsBtn, &QToolButton::clicked, this, [this, fsBtn]() {
        auto* app = APPLICATION;
        const bool on = !app->settings()->get("TouchFullscreen").toBool();
        app->settings()->set("TouchFullscreen", on);
        fsBtn->setText(on ? tr("Увімкнено") : tr("Вимкнено"));
        auto* win = app->mainWindow();
        if (win)
            QTimer::singleShot(0, win, [win, on]() { on ? win->showFullScreen() : win->showNormal(); });
    });
    fsRow->addWidget(fsBtn);
    layout->addLayout(fsRow);

    m_ramValueLabel->setFixedWidth(110);
}

void UTQuickSettings::refreshFromSettings()
{
    auto* app = APPLICATION;
    const int maxRam = app->settings()->get("MaxMemAlloc").toInt();
    m_ramSlider->blockSignals(true);
    m_ramSlider->setValue(qBound(m_ramSlider->minimum(), maxRam, m_ramSlider->maximum()));
    m_ramSlider->blockSignals(false);
    m_ramValueLabel->setText(QString::number(m_ramSlider->value()) + " MiB");
}

void UTQuickSettings::toggle()
{
    auto* screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;
    const QRect geo = screen->geometry();
    const int w = geo.width();
    const int h = 190;
    if (isVisible()) {
        slide(false);
        return;
    }
    refreshFromSettings();
    setGeometry(geo.x(), geo.bottom() - h + 1, w, h);
    show();
    raise();
    slide(true);
}

void UTQuickSettings::slide(bool up)
{
    auto* screen = QGuiApplication::primaryScreen();
    if (!screen || m_sliding)
        return;
    m_sliding = true;
    const QRect geo = geometry();
    const int shownY = geo.bottom() - height() + 1;
    const int hiddenY = screen->geometry().bottom() + 4;
    auto* anim = new QPropertyAnimation(this, "pos", this);
    anim->setDuration(up ? 220 : 180);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->setStartValue(QPoint(geo.x(), up ? hiddenY : shownY));
    anim->setEndValue(QPoint(geo.x(), up ? shownY : hiddenY));
    connect(anim, &QPropertyAnimation::finished, this, [this, up]() {
        m_sliding = false;
        if (!up)
            hide();
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

bool UTQuickSettings::eventFilter(QObject* watched, QEvent* event)
{
    // Hide when the user taps anywhere outside the panel.
    if (isVisible() && event->type() == QEvent::MouseButtonPress) {
        auto* w = static_cast<QWidget*>(watched);
        if (w && w != this && !isAncestorOf(w)) {
            if (w->window() != window())
                QTimer::singleShot(0, this, &QWidget::hide);
        }
    }
    return QWidget::eventFilter(watched, event);
}
