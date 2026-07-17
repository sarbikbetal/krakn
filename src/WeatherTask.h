#pragma once

// Resolves location (ip-api.com when in auto mode) and periodically fetches
// current weather from Open-Meteo, publishing to State::setWeather().
namespace WeatherTask {
void start();
}
