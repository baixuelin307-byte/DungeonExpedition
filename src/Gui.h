#pragma once
#ifdef DUNGEON_GUI
#include <memory>

#include "Input.h"

class GuiInput : public Input {
public:
    GuiInput();
    ~GuiInput() override;

    int choose(const std::string& prompt, int lo, int hi) override;
    int pick(const std::string& title, const std::vector<std::string>& labels,
             bool back = false, const std::vector<bool>& enabled = {}) override;
    void attach(const GameContext* ctx) override;
    void showEnd(const std::string& headline, bool victory) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
#endif
