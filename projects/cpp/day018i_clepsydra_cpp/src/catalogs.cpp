#include "catalogs.hpp"

#include <cmath>

namespace clepsydra {

const std::array<EcoProcessSpec, NUM_ECOSYSTEMS>& eco_process_catalog() {
    static const std::array<EcoProcessSpec, NUM_ECOSYSTEMS> kSpecs = {{
        EcoProcessSpec{
            0,
            52.0000,
            0.8500,
            1.4500,
            0.0120,
            0.4200,
            0.1800,
        },
        EcoProcessSpec{
            1,
            53.1000,
            0.8900,
            1.5000,
            0.0140,
            0.4500,
            0.2000,
        },
        EcoProcessSpec{
            2,
            54.2000,
            0.9300,
            1.5500,
            0.0160,
            0.4800,
            0.2200,
        },
        EcoProcessSpec{
            3,
            55.3000,
            0.9700,
            1.6000,
            0.0180,
            0.5100,
            0.2400,
        },
        EcoProcessSpec{
            4,
            56.4000,
            1.0100,
            1.6500,
            0.0200,
            0.5400,
            0.2600,
        },
        EcoProcessSpec{
            5,
            57.5000,
            1.0500,
            1.7000,
            0.0120,
            0.5700,
            0.2800,
        },
        EcoProcessSpec{
            6,
            58.6000,
            1.0900,
            1.4500,
            0.0140,
            0.6000,
            0.3000,
        },
        EcoProcessSpec{
            7,
            52.0000,
            1.1300,
            1.5000,
            0.0160,
            0.6300,
            0.3200,
        },
        EcoProcessSpec{
            8,
            53.1000,
            1.1700,
            1.5500,
            0.0180,
            0.4200,
            0.3400,
        },
        EcoProcessSpec{
            9,
            54.2000,
            0.8500,
            1.6000,
            0.0200,
            0.4500,
            0.3600,
        },
        EcoProcessSpec{
            10,
            55.3000,
            0.8900,
            1.6500,
            0.0120,
            0.4800,
            0.3800,
        },
        EcoProcessSpec{
            11,
            56.4000,
            0.9300,
            1.7000,
            0.0140,
            0.5100,
            0.1800,
        },
        EcoProcessSpec{
            12,
            57.5000,
            0.9700,
            1.4500,
            0.0160,
            0.5400,
            0.2000,
        },
        EcoProcessSpec{
            13,
            58.6000,
            1.0100,
            1.5000,
            0.0180,
            0.5700,
            0.2200,
        },
        EcoProcessSpec{
            14,
            52.0000,
            1.0500,
            1.5500,
            0.0200,
            0.6000,
            0.2400,
        },
        EcoProcessSpec{
            15,
            53.1000,
            1.0900,
            1.6000,
            0.0120,
            0.6300,
            0.2600,
        },
        EcoProcessSpec{
            16,
            54.2000,
            1.1300,
            1.6500,
            0.0140,
            0.4200,
            0.2800,
        },
        EcoProcessSpec{
            17,
            55.3000,
            1.1700,
            1.7000,
            0.0160,
            0.4500,
            0.3000,
        },
        EcoProcessSpec{
            18,
            56.4000,
            0.8500,
            1.4500,
            0.0180,
            0.4800,
            0.3200,
        },
        EcoProcessSpec{
            19,
            57.5000,
            0.8900,
            1.5000,
            0.0200,
            0.5100,
            0.3400,
        },
        EcoProcessSpec{
            20,
            58.6000,
            0.9300,
            1.5500,
            0.0120,
            0.5400,
            0.3600,
        },
        EcoProcessSpec{
            21,
            52.0000,
            0.9700,
            1.6000,
            0.0140,
            0.5700,
            0.3800,
        },
        EcoProcessSpec{
            22,
            53.1000,
            1.0100,
            1.6500,
            0.0160,
            0.6000,
            0.1800,
        },
        EcoProcessSpec{
            23,
            54.2000,
            1.0500,
            1.7000,
            0.0180,
            0.6300,
            0.2000,
        },
        EcoProcessSpec{
            24,
            55.3000,
            1.0900,
            1.4500,
            0.0200,
            0.4200,
            0.2200,
        },
        EcoProcessSpec{
            25,
            56.4000,
            1.1300,
            1.5000,
            0.0120,
            0.4500,
            0.2400,
        },
        EcoProcessSpec{
            26,
            57.5000,
            1.1700,
            1.5500,
            0.0140,
            0.4800,
            0.2600,
        },
        EcoProcessSpec{
            27,
            58.6000,
            0.8500,
            1.6000,
            0.0160,
            0.5100,
            0.2800,
        },
        EcoProcessSpec{
            28,
            52.0000,
            0.8900,
            1.6500,
            0.0180,
            0.5400,
            0.3000,
        },
        EcoProcessSpec{
            29,
            53.1000,
            0.9300,
            1.7000,
            0.0200,
            0.5700,
            0.3200,
        },
    }};
    return kSpecs;
}

bool verify_process_catalog() {
    const auto& cat = eco_process_catalog();
    for (std::size_t i = 0; i < NUM_ECOSYSTEMS; ++i) {
        if (!std::isfinite(cat[i].ro_pressure_bar) || !std::isfinite(cat[i].specific_kwh_per_unit)) return false;
        if (cat[i].eco_id != i) return false;
    }
    return true;
}

double role_process_weight(std::size_t role_id) {
    switch (role_id) {
        case 0: return 0.7500;
        case 1: return 0.7600;
        case 2: return 0.7700;
        case 3: return 0.7800;
        case 4: return 0.7900;
        case 5: return 0.8000;
        case 6: return 0.8100;
        case 7: return 0.8200;
        case 8: return 0.8300;
        case 9: return 0.8400;
        case 10: return 0.8500;
        case 11: return 0.8600;
        case 12: return 0.8700;
        case 13: return 0.8800;
        case 14: return 0.8900;
        case 15: return 0.9000;
        case 16: return 0.9100;
        case 17: return 0.9200;
        case 18: return 0.9300;
        case 19: return 0.9400;
        case 20: return 0.9500;
        case 21: return 0.9600;
        case 22: return 0.9700;
        case 23: return 0.9800;
        case 24: return 0.9900;
        case 25: return 0.7500;
        case 26: return 0.7600;
        case 27: return 0.7700;
        case 28: return 0.7800;
        case 29: return 0.7900;
        case 30: return 0.8000;
        case 31: return 0.8100;
        case 32: return 0.8200;
        case 33: return 0.8300;
        case 34: return 0.8400;
        case 35: return 0.8500;
        case 36: return 0.8600;
        case 37: return 0.8700;
        case 38: return 0.8800;
        case 39: return 0.8900;
        case 40: return 0.9000;
        case 41: return 0.9100;
        case 42: return 0.9200;
        case 43: return 0.9300;
        case 44: return 0.9400;
        case 45: return 0.9500;
        case 46: return 0.9600;
        case 47: return 0.9700;
        case 48: return 0.9800;
        case 49: return 0.9900;
        case 50: return 0.7500;
        case 51: return 0.7600;
        case 52: return 0.7700;
        case 53: return 0.7800;
        case 54: return 0.7900;
        case 55: return 0.8000;
        case 56: return 0.8100;
        case 57: return 0.8200;
        case 58: return 0.8300;
        case 59: return 0.8400;
        case 60: return 0.8500;
        case 61: return 0.8600;
        case 62: return 0.8700;
        case 63: return 0.8800;
        case 64: return 0.8900;
        case 65: return 0.9000;
        case 66: return 0.9100;
        case 67: return 0.9200;
        case 68: return 0.9300;
        case 69: return 0.9400;
        case 70: return 0.9500;
        case 71: return 0.9600;
        case 72: return 0.9700;
        case 73: return 0.9800;
        case 74: return 0.9900;
        case 75: return 0.7500;
        case 76: return 0.7600;
        case 77: return 0.7700;
        case 78: return 0.7800;
        case 79: return 0.7900;
        case 80: return 0.8000;
        case 81: return 0.8100;
        case 82: return 0.8200;
        case 83: return 0.8300;
        case 84: return 0.8400;
        case 85: return 0.8500;
        case 86: return 0.8600;
        case 87: return 0.8700;
        case 88: return 0.8800;
        case 89: return 0.8900;
        case 90: return 0.9000;
        case 91: return 0.9100;
        case 92: return 0.9200;
        case 93: return 0.9300;
        case 94: return 0.9400;
        case 95: return 0.9500;
        case 96: return 0.9600;
        case 97: return 0.9700;
        case 98: return 0.9800;
        case 99: return 0.9900;
        case 100: return 0.7500;
        case 101: return 0.7600;
        case 102: return 0.7700;
        case 103: return 0.7800;
        case 104: return 0.7900;
        case 105: return 0.8000;
        case 106: return 0.8100;
        case 107: return 0.8200;
        case 108: return 0.8300;
        case 109: return 0.8400;
        case 110: return 0.8500;
        case 111: return 0.8600;
        case 112: return 0.8700;
        case 113: return 0.8800;
        case 114: return 0.8900;
        case 115: return 0.9000;
        case 116: return 0.9100;
        case 117: return 0.9200;
        case 118: return 0.9300;
        case 119: return 0.9400;
        case 120: return 0.9500;
        case 121: return 0.9600;
        case 122: return 0.9700;
        case 123: return 0.9800;
        case 124: return 0.9900;
        case 125: return 0.7500;
        case 126: return 0.7600;
        case 127: return 0.7700;
        case 128: return 0.7800;
        case 129: return 0.7900;
        case 130: return 0.8000;
        case 131: return 0.8100;
        case 132: return 0.8200;
        case 133: return 0.8300;
        case 134: return 0.8400;
        case 135: return 0.8500;
        case 136: return 0.8600;
        case 137: return 0.8700;
        case 138: return 0.8800;
        case 139: return 0.8900;
        case 140: return 0.9000;
        case 141: return 0.9100;
        case 142: return 0.9200;
        case 143: return 0.9300;
        case 144: return 0.9400;
        case 145: return 0.9500;
        case 146: return 0.9600;
        case 147: return 0.9700;
        case 148: return 0.9800;
        case 149: return 0.9900;
        case 150: return 0.7500;
        case 151: return 0.7600;
        case 152: return 0.7700;
        case 153: return 0.7800;
        case 154: return 0.7900;
        case 155: return 0.8000;
        case 156: return 0.8100;
        case 157: return 0.8200;
        case 158: return 0.8300;
        case 159: return 0.8400;
        case 160: return 0.8500;
        case 161: return 0.8600;
        case 162: return 0.8700;
        case 163: return 0.8800;
        case 164: return 0.8900;
        case 165: return 0.9000;
        case 166: return 0.9100;
        case 167: return 0.9200;
        case 168: return 0.9300;
        case 169: return 0.9400;
        case 170: return 0.9500;
        case 171: return 0.9600;
        case 172: return 0.9700;
        case 173: return 0.9800;
        case 174: return 0.9900;
        case 175: return 0.7500;
        case 176: return 0.7600;
        case 177: return 0.7700;
        case 178: return 0.7800;
        case 179: return 0.7900;
        case 180: return 0.8000;
        case 181: return 0.8100;
        case 182: return 0.8200;
        case 183: return 0.8300;
        case 184: return 0.8400;
        case 185: return 0.8500;
        case 186: return 0.8600;
        case 187: return 0.8700;
        case 188: return 0.8800;
        case 189: return 0.8900;
        case 190: return 0.9000;
        case 191: return 0.9100;
        case 192: return 0.9200;
        case 193: return 0.9300;
        case 194: return 0.9400;
        case 195: return 0.9500;
        case 196: return 0.9600;
        case 197: return 0.9700;
        case 198: return 0.9800;
        case 199: return 0.9900;
        case 200: return 0.7500;
        case 201: return 0.7600;
        case 202: return 0.7700;
        case 203: return 0.7800;
        case 204: return 0.7900;
        case 205: return 0.8000;
        case 206: return 0.8100;
        case 207: return 0.8200;
        case 208: return 0.8300;
        case 209: return 0.8400;
        case 210: return 0.8500;
        case 211: return 0.8600;
        case 212: return 0.8700;
        case 213: return 0.8800;
        case 214: return 0.8900;
        case 215: return 0.9000;
        case 216: return 0.9100;
        case 217: return 0.9200;
        case 218: return 0.9300;
        case 219: return 0.9400;
        case 220: return 0.9500;
        case 221: return 0.9600;
        case 222: return 0.9700;
        case 223: return 0.9800;
        case 224: return 0.9900;
        case 225: return 0.7500;
        case 226: return 0.7600;
        case 227: return 0.7700;
        case 228: return 0.7800;
        case 229: return 0.7900;
        case 230: return 0.8000;
        case 231: return 0.8100;
        case 232: return 0.8200;
        case 233: return 0.8300;
        case 234: return 0.8400;
        case 235: return 0.8500;
        case 236: return 0.8600;
        case 237: return 0.8700;
        case 238: return 0.8800;
        case 239: return 0.8900;
        case 240: return 0.9000;
        case 241: return 0.9100;
        case 242: return 0.9200;
        case 243: return 0.9300;
        case 244: return 0.9400;
        case 245: return 0.9500;
        case 246: return 0.9600;
        case 247: return 0.9700;
        case 248: return 0.9800;
        case 249: return 0.9900;
        case 250: return 0.7500;
        case 251: return 0.7600;
        case 252: return 0.7700;
        case 253: return 0.7800;
        case 254: return 0.7900;
        case 255: return 0.8000;
        case 256: return 0.8100;
        case 257: return 0.8200;
        case 258: return 0.8300;
        case 259: return 0.8400;
        case 260: return 0.8500;
        case 261: return 0.8600;
        case 262: return 0.8700;
        case 263: return 0.8800;
        case 264: return 0.8900;
        case 265: return 0.9000;
        case 266: return 0.9100;
        case 267: return 0.9200;
        case 268: return 0.9300;
        case 269: return 0.9400;
        case 270: return 0.9500;
        case 271: return 0.9600;
        case 272: return 0.9700;
        case 273: return 0.9800;
        case 274: return 0.9900;
        case 275: return 0.7500;
        case 276: return 0.7600;
        case 277: return 0.7700;
        case 278: return 0.7800;
        case 279: return 0.7900;
        case 280: return 0.8000;
        case 281: return 0.8100;
        case 282: return 0.8200;
        case 283: return 0.8300;
        case 284: return 0.8400;
        case 285: return 0.8500;
        case 286: return 0.8600;
        case 287: return 0.8700;
        case 288: return 0.8800;
        case 289: return 0.8900;
        case 290: return 0.9000;
        case 291: return 0.9100;
        case 292: return 0.9200;
        case 293: return 0.9300;
        case 294: return 0.9400;
        case 295: return 0.9500;
        case 296: return 0.9600;
        case 297: return 0.9700;
        case 298: return 0.9800;
        case 299: return 0.9900;
        case 300: return 0.7500;
        case 301: return 0.7600;
        case 302: return 0.7700;
        case 303: return 0.7800;
        case 304: return 0.7900;
        case 305: return 0.8000;
        case 306: return 0.8100;
        case 307: return 0.8200;
        case 308: return 0.8300;
        case 309: return 0.8400;
        case 310: return 0.8500;
        case 311: return 0.8600;
        case 312: return 0.8700;
        case 313: return 0.8800;
        case 314: return 0.8900;
        case 315: return 0.9000;
        case 316: return 0.9100;
        case 317: return 0.9200;
        case 318: return 0.9300;
        case 319: return 0.9400;
        case 320: return 0.9500;
        case 321: return 0.9600;
        case 322: return 0.9700;
        case 323: return 0.9800;
        case 324: return 0.9900;
        case 325: return 0.7500;
        case 326: return 0.7600;
        case 327: return 0.7700;
        case 328: return 0.7800;
        case 329: return 0.7900;
        default: return 1.0;
    }
}

} // namespace clepsydra
