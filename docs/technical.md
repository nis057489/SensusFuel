# How it works

| | |
|---|---|
| `SensusFuel.exe` (`view/`) | shows `qml/main.qml` with the unit's own Qt 5.1 and talks to the unit: where the app may draw, the network permit, the car's position and units |
| `SensusFuelService.exe` (`core/`) | plain C without a C library: settings, sources, ranking, HTTPS with BearSSL. Its address for the screen is `127.0.0.1:47146` (`core/api.c`) |

The start-up, HMI, network and position code is that of Weather for Sensus; its `docs/technical.md` explains it. New here:

* `core/sources.c`: one function for each source, all of which give the same list of `station`. `source_for` picks one by the country and region of the nearest place in `content/places.tsv`; near a border that can be the neighbour's.
* `core/fuel.c`: when to ask, the keys, and `fuel_stations_json`, the only place that decides what is the cheapest and the nearest.
* Asked again when the source's time is up (`fresh`), after 5 km, or when a setting needs it, and only while somebody looks. When a source of prices fails and there is no older list, the map is asked.
* France gives 100 stations for a question and Paris has more, so it is asked three times: by distance, by the price of 95, by the price of 98. For diesel twice.
* Romania (`/pmonsvc/Gas/GetGasItemsByLatLon`, seen on 2026-12-31, not documented by its owner): `buffer` is in metres, and 5000 works while 6000 gives `{}`; one product a question (11 standard and 12 premium petrol, 21 and 22 diesel; two at once give no stations); at most 50 prices, by `OrderBy=price` or `dist`. So seven circles are asked, 14 to 16 questions, which reach about 10 km (`reach`). `updatedate` is Romanian time and belongs to the station. XML unless JSON is asked for. The server sends the wrong intermediate certificate, which BearSSL does not look for by itself: the right one is in `content/intermediates.pem`.
* Petrol and diesel are never in one list: changing between them asks the source again. In a diesel list `p95` is ordinary and `p98` premium diesel. Western Australia has a feed for each (4 and 11), and many stations are only in the second.
* Queensland and South Australia: `FuelId` 5 is taken for premium 95 and 8 for premium 98, 3 for diesel and 14 for premium diesel, prices are tenths of a cent, 9999 is "none". This is from memory of how others use it and **has to be checked with a real token** (`/Subscriber/GetCountryFuelTypes?countryId=21`).
* `core/platform/posix.c` is only for tests and the preview on Linux and macOS.

Logs: `view.log` and `fuel.log` in `\HDD3\Qt\0x000000D6\data`, copied to a USB stick that has a folder `Fuel-logs`. Neither the position nor a key is in them.

# What is asked of the unit for navigation and consumption

Both were read from the 3.2's own files.

* `QVICIFBuiltInNavi::RequestBuiltInNaviDestination(int longitude, int latitude)` of `QtVictoriaIF.dll`, in thousandths of an arcsecond. `QtArbiter.exe` drops it when a Qt navigation app runs and otherwise gives it to the built-in navigation. It works in a car with a 3.2. Whether the navigation asks before it replaces a route is not known.
* `APS_UserDataSetting::GetAvgFuelConsumption()` and `GetFuelConsumptionUnit()` of `AppSettingLib.dll`. The scale is assumed to be tenths. In a car in its battery save mode it was 0; whether it gives the real average with the engine on is not confirmed. Values outside 1.5 to 30 L/100 km, and any other unit than litres, are not used.
