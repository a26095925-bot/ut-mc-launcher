// SPDX-License-Identifier: GPL-3.0-only
/*
 *  UT MC Launcher - Ubuntu Touch style quick settings panel
 *  Copyright (C) 2026 UT MC Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QWidget>

class QLabel;
class QSlider;
class QVBoxLayout;

/**
 * @brief Swipe-up-from-bottom quick settings strip, Lomiri style.
 *
 * Shows RAM allocation (MinMemAlloc/MaxMemAlloc), the fullscreen toggle
 * and a big close chip. Frameless, always-on-top tool window that slides
 * in from the bottom edge of the primary screen.
 */
class UTQuickSettings : public QWidget {
    Q_OBJECT

   public:
    explicit UTQuickSettings(QWidget* parent = nullptr);

    /** Slide in from the bottom edge (or slide out if already visible). */
    void toggle();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    void buildUi();
    void refreshFromSettings();
    void slide(bool up);

    QLabel* m_titleLabel = nullptr;
    QLabel* m_ramValueLabel = nullptr;
    QSlider* m_ramSlider = nullptr;
    bool m_sliding = false;
};
