#pragma once

#include "DSP/GraintableEngine/Graintable.h"

#include <memory>
#include <string>
#include <vector>

namespace graintable::dsp
{

class GraintableLibrary
{
public:
    GraintableLibrary();

    [[nodiscard]] std::size_t size() const noexcept { return tables_.size(); }
    [[nodiscard]] const Graintable& getTable(std::size_t index) const noexcept;
    [[nodiscard]] const std::vector<Graintable>& getAllTables() const noexcept { return tables_; }
    [[nodiscard]] int findTableIndexById(const std::string& id) const noexcept;
    [[nodiscard]] std::vector<std::string> getDisplayNames() const;

private:
    void buildFactoryLibrary();
    std::vector<Graintable> tables_;
};

} // namespace graintable::dsp
