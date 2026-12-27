#pragma once

#include <memory>

#include "app/Theme.h"

class GraphicsDevice;

// Botones de ventana estilo macOS (rojo/amarillo/verde) sobre las ventanas de Windows.
// Basado en el diseño probado de macdock-3.8 (MacButtons.cs), portado a C++20 + Direct2D/WIC nativo.
class MacWindowButtons {
public:
    MacWindowButtons();
    ~MacWindowButtons();

    MacWindowButtons(const MacWindowButtons&) = delete;
    MacWindowButtons& operator=(const MacWindowButtons&) = delete;

    void Initialize(HINSTANCE hInst, GraphicsDevice& gfx);
    void SetEnabled(bool enabled);
    void SetPaused(bool paused);
    void SetTheme(const Theme& theme);
    void Shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
