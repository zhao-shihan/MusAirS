// -*- C++ -*-
//
// Copyright 2024-2026  Shihan Zhao
//
// This file is part of MusAirS, an air shower simulation tool.
//
// MusAirS is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version.
//
// MusAirS is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
// A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// MusAirS. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "Mustard/Application/Subprogram.h++"

namespace MusAirS::Testing {

/// @brief Test the CRMC inelastic cross-section data set around its transition range.
class TestInelasticCrossSectionDataSet : public Mustard::Application::Subprogram {
public:
    TestInelasticCrossSectionDataSet();
    auto Main(int argc, char* argv[]) const -> int override;
};

} // namespace MusAirS::Testing
