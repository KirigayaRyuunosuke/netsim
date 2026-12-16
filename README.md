# NetSim – Symulator sieci lokalnej (L2/L3) w C++20

Lekki symulator/emulator sieci komputerowej napisany w **C++20**, operujący na faktycznych bajtach ramek **Ethernet II** (z opcjonalnym tagowaniem **IEEE 802.1Q VLAN** i sumą kontrolną **CRC-32 FCS**). Docelowo obsługuje urządzenia sieciowe (`Switch`, `Host`, `DhcpServer`) oraz mechanizmy **ARP**, **DHCP** i **ICMP**.

---

## Struktura projektu

```text
netsim/
├── CMakeLists.txt
├── main.cpp
├── config/
│   └── topology.json            # Definicja urządzeń i połączeń w sieci
└── src/
    ├── core/                    # Warstwa ramki i typów bazowych (net::core)
    │   ├── FrameHeader.*        # Klasa abstrakcyjna dla nagłówków protokołów
    │   ├── MacAddress.*         # 6-bajtowy adres MAC + parsowanie/walidacja
    │   ├── EthernetHeader.*     # Nagłówek Ethernet II + opcjonalny tag 802.1Q
    │   └── EthernetFrame.*      # Pełna ramka na kablu (padding do 46B + CRC-32)
    ├── devices/                 # Urządzenia sieciowe (net::devices)
    │   └── Device.*             # Klasa abstrakcyjna urządzenia (nazwa + MAC)
    └── io/                      # Warstwa odczytu/zapisu konfiguracji (net::io)
        ├── TopologyConfig.hpp   # Struktury danych konfiguracji
        ├── ITopologyLoader.hpp  # Interfejs ładowania topologii
        └── JsonTopologyLoader.* # Parser JSON (nlohmann/json)
```

---

## Wymagania i budowanie (Linux)

* Kompilator wspierający **C++20** (GCC >= 10 lub Clang >= 10)
* **CMake** >= 3.16
* Zależności (m.in. `nlohmann/json`) są pobierane automatycznie przez **CMake `FetchContent`** do katalogu `build/` — nie trzeba instalować żadnych bibliotek na stałe w systemie (przy pierwszym `cmake -B build` wymagany jest dostęp do internetu).

```bash
# Konfiguracja (pobierze zależności) i kompilacja
cmake -B build
cmake --build build

# Opcjonalnie: podpięcie compile_commands.json dla clangd w IDE
ln -sf build/compile_commands.json .

# Uruchomienie (z głównego katalogu, aby działała ścieżka config/topology.json)
./build/netsim
```

---

## Format topologii (`config/topology.json`)

Konfiguracja jest rozdzielona na dwie sekcje:
* **`devices`** – lista niezależnych urządzeń (`switch`, `host`, `dhcp_server`) wraz z ich parametrami wewnętrznymi (np. tryby portów `access`/`trunk` na switchu, pula adresów DHCP).
* **`links`** – lista połączeń wskazujących konkretne pary `(urządzenie, port) <-> (urządzenie, port)`.

Taki podział zapobiega duplikowaniu połączeń przy wielu switchach i oddziela okablowanie od logiki samych urządzeń.

---

## Wyjaśnienie bardziej zawiłych konstrukcji w kodzie

### 1. Nowoczesny C++ i STL

* **Klasy czysto abstrakcyjne jako interfejsy (`FrameHeader`, `ITopologyLoader`, `Device`)**
  C++ nie posiada słowa kluczowego `interface` znanego z Javy. Jego odpowiednikiem jest klasa zawierająca metody czysto wirtualne (`= 0`) oraz wirtualny destruktor (`virtual ~Klasa()`). Klasy pochodne używają słowa `override`, dzięki czemu kompilator pilnuje zgodności sygnatur.

* **`std::span<const std::uint8_t>` (`<span>`, C++20)**
  Lekki widok („okienko”) na ciągły fragment pamięci (np. `std::vector` lub `std::array`). Przekazuje jedynie wskaźnik i długość bez kopiowania danych ani alokacji pamięci. Metoda `.subspan(offset, length)` pozwala wyciąć np. sam payload lub odciąć ostatnie 4 bajty sumy kontrolnej bez tworzenia nowego wektora.

* **`std::optional<T>` (`<optional>`)**
  Bezpieczny kontener na wartość, która może nie istnieć (`std::nullopt`). Używany m.in. przy opcjonalnym tagu VLAN `802.1Q` w `EthernetHeader` oraz polach konfiguracji w `TopologyConfig`. Zamiast ręcznych flag `bool` lub surowych wskaźników (`nullptr`), sprawdzamy istnienie przez `.has_value()`.

* **`std::array<std::uint8_t, 6>` i `= default` na `operator==`**
  Bezpieczna nakładka na tablicę 6 bajtów o zerowym narzucie pamięciowym. W C++20 zapis `bool operator==(const MacAddress&) const = default;` automatycznie generuje porównanie wszystkich bajtów.

* **`std::move` i lista inicjalizacyjna w konstruktorach**
  Zapis `: name_(std::move(name))` tworzy pole bezpośrednio z przekazanego argumentu, „przejmując” jego wewnętrzny bufor pamięci (zamiast kopiować cały tekst czy wektor bajtów).

* **Anonimowa przestrzeń nazw `namespace { ... }` w plikach `.cpp`**
  Ogranicza widoczność funkcji pomocniczych (np. `parseHexNibble`, `appendUint16BE`) wyłącznie do danego pliku `.cpp` — zapobiega konfliktom nazw przy linkowaniu.

* **`enum class ... : std::uint16_t` oraz `explicit`**
  `enum class` zapobiega przypadkowym konwersjom na `int` i wymusza dokładny rozmiar w pamięci (tu 2 bajty dla `EtherType`). Konstruktor `explicit` przy `MacAddress` blokuje niejawne zamiany surowych tablic na obiekt adresu MAC.

---

### 2. Operacje bitowe i format ramki na kablu

* **Big-Endian (Network Byte Order) vs Little-Endian**
  Procesory x86_64 trzymają liczby wielobajtowe w pamięci odwrotnie (Little-Endian – młodszy bajt pierwszy). W sieci Ethernet obowiązuje **Big-Endian** (starszy bajt pierwszy). Funkcje `appendUint16BE` i `readUint16BE` rozbijają i składają liczby 16-bitowe za pomocą przesunięć bitowych:
  * zapis starszego bajtu: `(value >> 8) & 0xFF`
  * odczyt: `(static_cast<uint16_t>(b0) << 8) | b1`

* **Tagowanie IEEE 802.1Q (4 bajty wstawiane przed właściwy `EtherType`)**
  Gdy w `EthernetHeader` ustawiony jest `VlanTag8021Q`, serializator wstawia najpierw `TPID = 0x8100`, a następnie 16-bitowe pole **TCI** upakowane bitowo w `toTci()`:
  ```text
  Bit: 15 14 13 | 12  | 11 10  9  8  7  6  5  4  3  2  1  0
       [  PCP  ] [DEI] [               VID                 ]
        3 bity   1 bit              12 bitów (0..4095)
  ```
  Dzięki masce `0x8100` na bajtach `12..13` metoda `deserialize()` od razu rozpoznaje, czy ma do czynienia z ramką 14-bajtową (zwykły Eth2), czy 18-bajtową (Eth2 + 802.1Q).

* **Składanie adresu MAC z tekstu (`fromString`)**
  Każda para znaków szesnastkowych zamieniana jest na dwa półbajty (*nibbles*, po 4 bity) i łączona w jeden bajt wzorem `(high << 4) | low`.

* **Detekcja multicastu (`isMulticast`)**
  Wyrażenie `(bytes_[0] & 0x01) != 0` sprawdza najmłodszy bit pierwszego bajtu (bit I/G – *Individual/Group* w standardzie IEEE 802).

* **Padding i suma kontrolna CRC-32 FCS (`EthernetFrame`)**
  * Minimalny rozmiar ramki Ethernet na kablu to **64 bajty** (`14 B nagłówek + min. 46 B payload + 4 B FCS`). Jeśli payload jest krótszy, `toWireBytes()` dopełnia go zerami (`0x00`) do 46 bajtów.
  * Ostatnie 4 bajty to **FCS** wyliczany standardowym algorytmem **CRC-32 IEEE 802.3** (wielomian `0xEDB88320`). Przy odbiorze (`fromWireBytes`) suma jest przeliczana ponownie — niezgodność powoduje odrzucenie ramki wyjątkiem.
