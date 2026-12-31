# Entune 2.0 model IDs (DRA74x / Jacinto 6)

This page lists the Toyota Entune 2.0 Panasonic 13.5CY software/model ID
family based on the TI DRA74x (Jacinto 6) platform.

**OpenEntune testing boundary:** the v0.1.4 source release and the target details in
[entune-2.0.md](entune-2.0.md) are verified only on **`13TDANNA-DA11`**
(Toyota `86100-35412`, CQ-XT15EAAJ).  The other model IDs below belong to the
same Entune 2.0 / DRA74x software family, but have not been hardware-tested
with OpenEntune.  Back up the unit and use the USB-only menu first on any
untested model.

The model ID is the prefix such as `13TDDANA-DA11`; the suffix after the
underscore in a `.kwi` filename (`_0127`) is the firmware release number.

## Toyota Entune 2.0 — confirmed US/Mexico DRA74x family

| Head unit | Software/model ID | Model years / vehicles | Latest known official KWI |
| :--- | :--- | :--- | :--- |
| Entune Audio | **`13TBDANA-DA10`** | 2016–2018 Prius, Prius V, Tacoma, Tundra | `13TBDANA-DA10_0084.kwi` |
| Entune Audio | **`13TBDANA-DA11`** | 2018–2019 Yaris | `13TBDANA-DA11_0081.kwi` |
| Entune Audio | **`13TBDANA-DA20`** | 2019–2020 Prius, Prius Prime | `13TBDANA-DA20_0083.kwi` |
| Entune Audio Plus | **`13TDDANA-DA10`** | 2016–2018 Sequoia, Tacoma, Tundra | `13TDDANA-DA10_0127.kwi` |
| Entune Audio Plus | **`13TDDANA-DA11`** | 2016–2018 Avalon, Avalon HV | `13TDDANA-DA11_0127.kwi` |
| Entune Audio Plus | **`13TDDANA-DA12`** | Tundra (South America) | `13TDDANA-DA12_0097.kwi` |
| Entune Audio Plus | **`13TDDANA-DA13`** | 2018–2019 Yaris | `13TDDANA-DA13_0126.kwi` |
| Entune Audio Plus | **`13TDDANA-DA20`** | 2019 Sequoia, Tacoma, Tundra | `13TDDANA-DA20_0125.kwi` |
| Entune Premium Audio | **`13TDANNA-DA11`** | 2016–2018 4Runner, Highlander, Highlander HV, Sequoia, Sienna (2016–2017), Prius, Prius Prime, Prius V, Tacoma, Tundra | `13TDANNA-DA11_0167.kwi` |
| Entune Premium Audio | **`13TDANNA-DA12`** | 2016–2018 Avalon, Avalon HV | `13TDANNA-DA12_0167.kwi` |
| Entune Premium Audio | **`13TDANNA-DA21`** | 2019–2020 4Runner, Highlander, Highlander HV, Sequoia, Prius, Prius Prime, Tacoma, Tundra | `13TDANNA-DA21_0166.kwi` |

For the 2016–2020 Panasonic 13.5CY models covered by Toyota's final Entune 2.0
software update bulletin (**T-SB-0045-22 Rev1**, April 29, 2022; revised
June 3, 2022), the KWI files above are the latest known official releases.  No
newer Entune 2.0 firmware update bulletin has been identified, and Toyota
retired Entune App Suite services in October 2023.

These KWI files are version references only; OpenEntune does not distribute
`.kwi` files or automate stock firmware updates.  Before installing OpenEntune,
update the unit to the latest official stock firmware for its exact model ID,
confirm it boots normally, then back up the unit as described in
[install.md](install.md).  Do not flash a `.kwi` file intended for another
model ID.
