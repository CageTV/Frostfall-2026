/*
 * Frostfall 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#pragma once
// Local FormIDs (in Frostfall.esp) of the globals behind the original SkyUI meters. Generated from src/plugin/Frostfall and esl/map_frostfall.json.
// Per meter (exposure, wetness, weathersense): opacity, colour, fill direction, height, width, h anchor, v anchor, x, y.

namespace ids
{
	inline constexpr int kOldMeterFields = 9;
#ifdef FROSTFALL_ESL
	inline constexpr unsigned int oldMeters[3][kOldMeterFields] = {
		{ 0x000ACC, 0x000ACD, 0x000ACE, 0x000ACF, 0x000AD0, 0x000AD1, 0x000AD2, 0x000AD3, 0x000AD4 },  // Exposure
		{ 0x000AD9, 0x000AD5, 0x000AD6, 0x000AD8, 0x000ADB, 0x000AD7, 0x000ADA, 0x000ADC, 0x000ADD },  // Wetness
		{ 0x000AE2, 0x000ADE, 0x000ADF, 0x000AE1, 0x000AE4, 0x000AE0, 0x000AE3, 0x000AE5, 0x000AE6 },  // Weathersense
	};
	inline constexpr unsigned int oldMeterExposureColorWarm = 0x000AE9;
#else
	inline constexpr unsigned int oldMeters[3][kOldMeterFields] = {
		{ 0x07CA89, 0x07CA8A, 0x07CA8B, 0x07CA8C, 0x07CA8D, 0x07CA8E, 0x07CA8F, 0x07CA90, 0x07CA91 },  // Exposure
		{ 0x07CA96, 0x07CA92, 0x07CA93, 0x07CA95, 0x07CA98, 0x07CA94, 0x07CA97, 0x07CA99, 0x07CA9A },  // Wetness
		{ 0x07CA9F, 0x07CA9B, 0x07CA9C, 0x07CA9E, 0x07CAA1, 0x07CA9D, 0x07CAA0, 0x07CAA2, 0x07CAA3 },  // Weathersense
	};
	inline constexpr unsigned int oldMeterExposureColorWarm = 0x07CAA6;
#endif
}
