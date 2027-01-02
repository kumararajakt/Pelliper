#pragma once

#include <memory>

#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QStyleHints>

namespace PelliperTheme {

// Some desktop environments (e.g. CutefishOS) report Qt::ColorScheme::Dark at startup
// while leaving QApplication::palette() as light until a theme toggle occurs.
inline void installDarkFallbackPalette(QApplication &app)
{
#ifndef PELLIPER_USE_KDE
    auto appliedDarkFallbackPalette = std::make_shared<bool>(false);
    auto syncDarkFallbackPalette = [&app, appliedDarkFallbackPalette](Qt::ColorScheme scheme) {
        if (scheme == Qt::ColorScheme::Dark) {
            if (app.palette().color(QPalette::Window).lightness() > 127) {
                QPalette dark;
                dark.setColor(QPalette::Window, QColor(QStringLiteral("#232629")));
                dark.setColor(QPalette::WindowText, QColor(QStringLiteral("#eff0f1")));
                dark.setColor(QPalette::Base, QColor(QStringLiteral("#1b1e20")));
                dark.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#2a2e32")));
                dark.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#2a2e32")));
                dark.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#eff0f1")));
                dark.setColor(QPalette::Text, QColor(QStringLiteral("#eff0f1")));
                dark.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#a1a9b1")));
                dark.setColor(QPalette::Button, QColor(QStringLiteral("#31363b")));
                dark.setColor(QPalette::ButtonText, QColor(QStringLiteral("#eff0f1")));
                dark.setColor(QPalette::BrightText, QColor(QStringLiteral("#ffffff")));
                dark.setColor(QPalette::Highlight, QColor(QStringLiteral("#2980b9")));
                dark.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#ffffff")));
                dark.setColor(QPalette::Link, QColor(QStringLiteral("#5dade2")));
                dark.setColor(QPalette::Disabled, QPalette::Text, QColor(QStringLiteral("#a1a9b1")));
                dark.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(QStringLiteral("#a1a9b1")));
                dark.setColor(QPalette::Disabled, QPalette::WindowText, QColor(QStringLiteral("#a1a9b1")));
                app.setPalette(dark);
                *appliedDarkFallbackPalette = true;
            }
        } else if (*appliedDarkFallbackPalette) {
            app.setPalette(QPalette());
            *appliedDarkFallbackPalette = false;
        }
    };
    syncDarkFallbackPalette(app.styleHints()->colorScheme());
    QObject::connect(app.styleHints(), &QStyleHints::colorSchemeChanged, &app, syncDarkFallbackPalette);
#else
    Q_UNUSED(app)
#endif
}

} // namespace PelliperTheme
