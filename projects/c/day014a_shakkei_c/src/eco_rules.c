#include "eco_rules.h"
#include "rng.h"

ShEcoRuleOutcome sh_eval_eco_domain_rule(uint16_t eco_id, uint8_t rights_type, uint8_t territory_match,
                                         int32_t meta_eff_bp, int32_t clarity_eff_bp, uint8_t policy_id) {
    ShEcoRuleOutcome out = {0, 0, 0, 0, 0, 0, 5000};
    if (eco_id >= SH_NUM_ECOSYSTEMS) {
        return out;
    }
    const ShEcosystemDef *eco = &k_ecosystems[eco_id];

    switch (eco_id) {
        case 0: /* MusicRecordings: master sync needs high clarity */
            out.meta_bonus_bp = (clarity_eff_bp > 7500) ? 250 : -350;
            out.leak_delta_bp = (policy_id == 6) ? -120 : 80;
            out.special_score_bp = (clarity_eff_bp * 6 + meta_eff_bp * 4) / 10;
            break;
        case 1: /* MusicPublishing: mechanical & performance split */
            out.sublic_delta_bp = (policy_id == 1 || policy_id == 4) ? 450 : 0;
            out.expiry_delta_bp = -40;
            out.special_score_bp = (meta_eff_bp + clarity_eff_bp) / 2 - (rights_type == 5 ? 300 : 0);
            break;
        case 2: /* FilmProduction: theatrical windowing */
            out.territory_relax_bp = territory_match ? 300 : -400;
            out.clear_cap_delta = -2;
            out.special_score_bp = (territory_match ? 7200 : 4800) + (meta_eff_bp / 10);
            break;
        case 3: /* StreamingCatalog: high throughput SVOD fill */
            out.clear_cap_delta = 6;
            out.leak_delta_bp = 110;
            out.special_score_bp = (meta_eff_bp * 7 + clarity_eff_bp * 3) / 10;
            break;
        case 4: /* TvBroadcast: strict national slot */
            out.territory_relax_bp = territory_match ? 400 : -650;
            out.expiry_delta_bp = 90;
            out.special_score_bp = territory_match ? 7600 : 3900;
            break;
        case 5: /* RadioNetworks: blanket licensing friendly */
            out.clear_cap_delta = (policy_id == 1) ? 8 : 3;
            out.meta_bonus_bp = 200;
            out.special_score_bp = 6800 + (meta_eff_bp / 12);
            break;
        case 6: /* BookPublishing: print & ebook rights */
            out.expiry_delta_bp = -80;
            out.sublic_delta_bp = 250;
            out.special_score_bp = (clarity_eff_bp * 5 + meta_eff_bp * 5) / 10;
            break;
        case 7: /* NewspaperSyndication: fast turnaround, rapid expiry */
            out.expiry_delta_bp = 180;
            out.clear_cap_delta = 5;
            out.special_score_bp = 6900 + (territory_match ? 500 : -200);
            break;
        case 8: /* ComicsManga: high piracy exposure */
            out.leak_delta_bp = 190;
            out.meta_bonus_bp = (policy_id == 3) ? 350 : -150;
            out.special_score_bp = 6100 + (clarity_eff_bp - 5000) / 5;
            break;
        case 9: /* VideoGames: engine & asset bundle */
            out.clear_cap_delta = -1;
            out.leak_delta_bp = 140;
            out.special_score_bp = (meta_eff_bp * 4 + clarity_eff_bp * 6) / 10;
            break;
        case 10: /* MobileApps: store distribution */
            out.clear_cap_delta = 4;
            out.expiry_delta_bp = 60;
            out.special_score_bp = 6600 + (meta_eff_bp / 15);
            break;
        case 11: /* StockPhotography: standardized metadata */
            out.meta_bonus_bp = 450;
            out.clear_cap_delta = 8;
            out.special_score_bp = 7600 + (meta_eff_bp / 20);
            break;
        case 12: /* StockVideo: higher bandwidth/clearance cost */
            out.meta_bonus_bp = 250;
            out.clear_cap_delta = 3;
            out.special_score_bp = 7200 + (clarity_eff_bp / 18);
            break;
        case 13: /* FontsDesign: seat compliance */
            out.meta_bonus_bp = 500;
            out.sublic_delta_bp = 300;
            out.special_score_bp = 7700 + (meta_eff_bp / 25);
            break;
        case 14: /* ArchitectureDesignRights: national blueprint scope */
            out.territory_relax_bp = territory_match ? 350 : -500;
            out.leak_delta_bp = -90;
            out.special_score_bp = territory_match ? 7100 : 4500;
            break;
        case 15: /* SoftwareLicensing: entitlement verification */
            out.meta_bonus_bp = 150;
            out.expiry_delta_bp = 40;
            out.special_score_bp = 6800 + (clarity_eff_bp / 14);
            break;
        case 16: /* OpenSourceLicensing: minimal conflict, high sublicense */
            out.meta_bonus_bp = 850;
            out.territory_relax_bp = 950;
            out.sublic_delta_bp = 900;
            out.clear_cap_delta = 12;
            out.special_score_bp = 8600 + (meta_eff_bp / 20);
            break;
        case 17: /* EducationalContent: curriculum friendly */
            out.meta_bonus_bp = 400;
            out.territory_relax_bp = 350;
            out.special_score_bp = 7500 + (meta_eff_bp / 18);
            break;
        case 18: /* PodcastNetworks: ad-insertion clearance */
            out.clear_cap_delta = 4;
            out.sublic_delta_bp = 200;
            out.special_score_bp = 6900 + (clarity_eff_bp / 16);
            break;
        case 19: /* LiveEventRights: time-critical, high expiry */
            out.expiry_delta_bp = 240;
            out.territory_relax_bp = territory_match ? 250 : -600;
            out.special_score_bp = 5700 + (territory_match ? 900 : -700);
            break;
        case 20: /* GameModding: derivative UGC */
            out.sublic_delta_bp = 550;
            out.leak_delta_bp = 90;
            out.special_score_bp = 6800 + (clarity_eff_bp / 15);
            break;
        case 21: /* AudioSamples: dense micro-clearances */
            out.clear_cap_delta = -2;
            out.meta_bonus_bp = (policy_id == 2 || policy_id == 3) ? 400 : -200;
            out.special_score_bp = (meta_eff_bp * 5 + clarity_eff_bp * 5) / 10;
            break;
        case 22: /* SoundEffects: royalty-free pool */
            out.meta_bonus_bp = 600;
            out.clear_cap_delta = 7;
            out.special_score_bp = 7800 + (meta_eff_bp / 22);
            break;
        case 23: /* VoiceoverTalent: usage term sensitive */
            out.expiry_delta_bp = 80;
            out.territory_relax_bp = territory_match ? 200 : -300;
            out.special_score_bp = 6500 + (clarity_eff_bp / 15);
            break;
        case 24: /* TranslationRights: regional language transfer */
            out.sublic_delta_bp = 400;
            out.territory_relax_bp = 200;
            out.special_score_bp = 6600 + (meta_eff_bp / 15);
            break;
        case 25: /* SubtitleDubbing: sync & regional */
            out.clear_cap_delta = 2;
            out.expiry_delta_bp = 50;
            out.special_score_bp = 6700 + (meta_eff_bp / 16);
            break;
        case 26: /* MerchandiseLicensing: SKU approval bottleneck */
            out.clear_cap_delta = -3;
            out.leak_delta_bp = 120;
            out.special_score_bp = 5900 + (clarity_eff_bp / 12);
            break;
        case 27: /* CharacterLicensing: strict canon & ownership guard */
            out.meta_bonus_bp = -300;
            out.territory_relax_bp = -250;
            out.clear_cap_delta = -3;
            out.special_score_bp = (clarity_eff_bp * 7 + meta_eff_bp * 3) / 10 - 300;
            break;
        case 28: /* BrandCollaboration: co-brand exclusivity */
            out.sublic_delta_bp = -250;
            out.territory_relax_bp = territory_match ? 200 : -350;
            out.special_score_bp = 6000 + (territory_match ? 600 : -400);
            break;
        case 29: /* SportsMediaRights: ultra-short live window */
            out.expiry_delta_bp = 280;
            out.leak_delta_bp = 180;
            out.territory_relax_bp = territory_match ? 300 : -700;
            out.special_score_bp = 5600 + (territory_match ? 800 : -800);
            break;
        case 30: /* NewsArchives: provenance check */
            out.meta_bonus_bp = 200;
            out.expiry_delta_bp = -60;
            out.special_score_bp = 6900 + (meta_eff_bp / 14);
            break;
        case 31: /* AcademicPublishing: preprint & open repository */
            out.meta_bonus_bp = 700;
            out.territory_relax_bp = 750;
            out.sublic_delta_bp = 650;
            out.special_score_bp = 8100 + (meta_eff_bp / 20);
            break;
        case 32: /* GeodataMaps: tile & regional projection */
            out.clear_cap_delta = 3;
            out.territory_relax_bp = 150;
            out.special_score_bp = 6800 + (meta_eff_bp / 15);
            break;
        case 33: /* DatasetLicensing: provenance & schema */
            out.meta_bonus_bp = 150;
            out.sublic_delta_bp = 300;
            out.special_score_bp = 6700 + (clarity_eff_bp / 14);
            break;
        case 34: /* ModelTrainingData: opt-out & dense provenance */
            out.meta_bonus_bp = (policy_id == 3) ? 450 : -250;
            out.leak_delta_bp = 110;
            out.special_score_bp = (clarity_eff_bp * 6 + meta_eff_bp * 4) / 10 - 200;
            break;
        case 35: /* UserGeneratedContent: high volume, revshare */
            out.clear_cap_delta = 6;
            out.leak_delta_bp = 160;
            out.sublic_delta_bp = 350;
            out.special_score_bp = 6600 + (meta_eff_bp / 16);
            break;
        case 36: /* PublicDomainRestoration: zero rights conflict, clean meta */
            out.meta_bonus_bp = 950;
            out.territory_relax_bp = 1000;
            out.sublic_delta_bp = 1000;
            out.clear_cap_delta = 14;
            out.special_score_bp = 8800 + (meta_eff_bp / 25);
            break;
        case 37: /* MuseumImaging: non-commercial preservation */
            out.meta_bonus_bp = 550;
            out.leak_delta_bp = -100;
            out.special_score_bp = 7800 + (meta_eff_bp / 20);
            break;
        case 38: /* EducationalVideo: institutional access */
            out.meta_bonus_bp = 420;
            out.territory_relax_bp = 320;
            out.special_score_bp = 7400 + (meta_eff_bp / 18);
            break;
        case 39: /* AdvertisingCreative: campaign buyout terms */
            out.expiry_delta_bp = 160;
            out.sublic_delta_bp = -200;
            out.special_score_bp = 6100 + (clarity_eff_bp / 14);
            break;
        default:
            break;
    }

    (void)eco;
    out.special_score_bp = (int32_t)sh_clamp_i64(out.special_score_bp, 0, 10000);
    return out;
}

bool sh_verify_all_40_eco_rules(uint16_t *distinct_count) {
    uint64_t sigs[SH_NUM_ECOSYSTEMS];
    uint16_t distinct = 0;
    for (uint16_t e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        ShEcoRuleOutcome a = sh_eval_eco_domain_rule(e, 1, 1, 7000, 6800, 0);
        ShEcoRuleOutcome b = sh_eval_eco_domain_rule(e, 2, 0, 5200, 4900, 3);
        uint64_t h = sh_fnv1a_init();
        h = sh_fnv1a_i64(h, a.meta_bonus_bp);
        h = sh_fnv1a_i64(h, a.territory_relax_bp);
        h = sh_fnv1a_i64(h, a.expiry_delta_bp);
        h = sh_fnv1a_i64(h, a.leak_delta_bp);
        h = sh_fnv1a_i64(h, a.clear_cap_delta);
        h = sh_fnv1a_i64(h, a.sublic_delta_bp);
        h = sh_fnv1a_i64(h, a.special_score_bp);
        h = sh_fnv1a_i64(h, b.special_score_bp);
        h = sh_fnv1a_i64(h, k_ecosystems[e].bench_target_bp);
        sigs[e] = h;
        bool seen = false;
        for (uint16_t j = 0; j < e; ++j) {
            if (sigs[j] == h) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            distinct++;
        }
    }
    if (distinct_count) {
        *distinct_count = distinct;
    }
    return distinct >= 35;
}
