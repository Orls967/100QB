#include "eco_rules.h"

#include <math.h>
#include <string.h>

static double clamp_bp(double x) {
    if (x < 0.0) return 0.0;
    if (x > 10000.0) return 10000.0;
    return x;
}

SyEcoDomainEval sy_eval_ecosystem_domain_rule(const SyEcosystemSpec *eco,
                                              const SyQuotaLedger *l,
                                              int64_t drej_ph,
                                              int64_t conflict_sum) {
    SyEcoDomainEval ev;
    memset(&ev, 0, sizeof(ev));
    ev.eco_id = eco->id;
    if (l->offered_ph <= 0) return ev;

    double off = (double)l->offered_ph;
    double srv = (double)l->served_ph / off;
    double div = (double)l->diverted_ph / off;
    double wait = (double)l->waitlisted_ph / off;
    double ns = (double)l->noshow_ph / off;
    double rej = (double)l->rejected_ph / off;
    double drej = (double)drej_ph / off;
    double conf = (double)conflict_sum / (off + 1.0);
    double frag = (double)eco->eco_fragility_bp / 10000.0;

    double score = 0.0;
    double stress = 0.0;
    bool gate = true;

    switch (eco->id) {
        case 0: /* BeachCoast */
            score = (srv * 0.62 + div * 0.22 + (1.0 - drej) * 0.16 - frag * 0.08) * 10000.0;
            stress = (drej * 0.60 + ns * 0.40) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 1: /* CoralReefDive: strict fragility */
            score = ((1.0 - drej) * 0.48 + srv * 0.34 + div * 0.18 - frag * 0.12) * 10000.0;
            stress = (drej * 0.80 + rej * 0.20) * 10000.0;
            gate = (drej <= 0.60);
            break;
        case 2: /* MangroveTrail */
            score = (srv * 0.46 + (1.0 - drej) * 0.32 + div * 0.22) * 10000.0;
            stress = (drej * 0.65 + ns * 0.35) * 10000.0;
            gate = (srv >= 0.18);
            break;
        case 3: /* VolcanoTrek: safety + noshow */
            score = ((1.0 - drej) * 0.42 + srv * 0.38 + wait * 0.20 - ns * 0.15) * 10000.0;
            stress = (ns * 0.50 + drej * 0.50) * 10000.0;
            gate = (ns <= 0.30);
            break;
        case 4: /* MountainPeak */
            score = ((1.0 - drej) * 0.44 + srv * 0.36 + div * 0.20) * 10000.0;
            stress = (drej * 0.60 + ns * 0.40) * 10000.0;
            gate = (drej <= 0.65);
            break;
        case 5: /* Waterfall */
            score = (srv * 0.54 + div * 0.26 + (1.0 - drej) * 0.20) * 10000.0;
            stress = (drej * 0.55 + rej * 0.45) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 6: /* CaveSystem: tight microclimate */
            score = ((1.0 - drej) * 0.52 + srv * 0.32 + wait * 0.16) * 10000.0;
            stress = (drej * 0.85 + ns * 0.15) * 10000.0;
            gate = (drej <= 0.55);
            break;
        case 7: /* NationalPark */
            score = (srv * 0.50 + div * 0.28 + (1.0 - drej) * 0.22) * 10000.0;
            stress = (drej * 0.60 + conf * 0.40) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 8: /* WildlifeSafari */
            score = ((1.0 - drej) * 0.46 + srv * 0.36 + div * 0.18) * 10000.0;
            stress = (drej * 0.70 + ns * 0.30) * 10000.0;
            gate = (drej <= 0.60);
            break;
        case 9: /* BirdSanctuary */
            score = ((1.0 - drej) * 0.54 + srv * 0.30 + div * 0.16) * 10000.0;
            stress = (drej * 0.80 + conf * 0.20) * 10000.0;
            gate = (drej <= 0.55);
            break;
        case 10: /* RiceTerraceTour */
            score = (srv * 0.56 + div * 0.24 + (1.0 - conf) * 0.20) * 10000.0;
            stress = (conf * 0.45 + drej * 0.55) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 11: /* TeaEstateVisit */
            score = (srv * 0.58 + div * 0.26 + (1.0 - ns) * 0.16) * 10000.0;
            stress = (ns * 0.45 + rej * 0.55) * 10000.0;
            gate = (srv >= 0.22);
            break;
        case 12: /* CoffeeFarmTour */
            score = (srv * 0.60 + div * 0.26 + wait * 0.14) * 10000.0;
            stress = (rej * 0.60 + ns * 0.40) * 10000.0;
            gate = (srv >= 0.22);
            break;
        case 13: /* HistoricTemple */
            score = ((1.0 - drej) * 0.40 + srv * 0.42 + div * 0.18 - conf * 0.10) * 10000.0;
            stress = (drej * 0.55 + conf * 0.45) * 10000.0;
            gate = (srv >= 0.18);
            break;
        case 14: /* OldTownHeritage */
            score = (srv * 0.54 + div * 0.28 + (1.0 - conf) * 0.18) * 10000.0;
            stress = (conf * 0.50 + drej * 0.50) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 15: /* MuseumDistrict */
            score = (srv * 0.62 + div * 0.24 + wait * 0.14) * 10000.0;
            stress = (rej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.25);
            break;
        case 16: /* FestivalGrounds */
            score = (srv * 0.58 + wait * 0.24 + div * 0.18 - conf * 0.12) * 10000.0;
            stress = (conf * 0.50 + drej * 0.50) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 17: /* CulinaryStreet */
            score = (srv * 0.68 + div * 0.20 + (1.0 - ns) * 0.12) * 10000.0;
            stress = (conf * 0.40 + rej * 0.60) * 10000.0;
            gate = (srv >= 0.25);
            break;
        case 18: /* NightMarket */
            score = (srv * 0.66 + div * 0.22 + wait * 0.12) * 10000.0;
            stress = (rej * 0.55 + conf * 0.45) * 10000.0;
            gate = (srv >= 0.25);
            break;
        case 19: /* ShoppingDistrict */
            score = (srv * 0.70 + div * 0.20 + wait * 0.10) * 10000.0;
            stress = (rej * 0.60 + ns * 0.40) * 10000.0;
            gate = (srv >= 0.28);
            break;
        case 20: /* ThemePark */
            score = (srv * 0.60 + wait * 0.26 + div * 0.14) * 10000.0;
            stress = (drej * 0.50 + ns * 0.50) * 10000.0;
            gate = (srv >= 0.22);
            break;
        case 21: /* CruisePort */
            score = (srv * 0.56 + div * 0.26 + wait * 0.18) * 10000.0;
            stress = (drej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 22: /* FerryHub */
            score = (srv * 0.60 + div * 0.28 + (1.0 - ns) * 0.12) * 10000.0;
            stress = (ns * 0.45 + rej * 0.55) * 10000.0;
            gate = (srv >= 0.24);
            break;
        case 23: /* AirportGateway */
            score = (srv * 0.66 + div * 0.22 + wait * 0.12) * 10000.0;
            stress = (rej * 0.50 + ns * 0.50) * 10000.0;
            gate = (srv >= 0.28);
            break;
        case 24: /* RailStation */
            score = (srv * 0.68 + div * 0.22 + (1.0 - ns) * 0.10) * 10000.0;
            stress = (ns * 0.40 + rej * 0.60) * 10000.0;
            gate = (srv >= 0.28);
            break;
        case 25: /* BusTerminal */
            score = (srv * 0.64 + div * 0.24 + wait * 0.12) * 10000.0;
            stress = (rej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.25);
            break;
        case 26: /* HotelCluster */
            score = (srv * 0.62 + wait * 0.22 + div * 0.16) * 10000.0;
            stress = (ns * 0.50 + rej * 0.50) * 10000.0;
            gate = (srv >= 0.24);
            break;
        case 27: /* HomestayNetwork */
            score = (srv * 0.56 + div * 0.26 + (1.0 - conf) * 0.18) * 10000.0;
            stress = (conf * 0.50 + ns * 0.50) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 28: /* CampingGrounds */
            score = (srv * 0.52 + (1.0 - drej) * 0.28 + div * 0.20) * 10000.0;
            stress = (drej * 0.60 + ns * 0.40) * 10000.0;
            gate = (srv >= 0.18);
            break;
        case 29: /* EcoLodge */
            score = ((1.0 - drej) * 0.42 + srv * 0.40 + div * 0.18) * 10000.0;
            stress = (drej * 0.70 + ns * 0.30) * 10000.0;
            gate = (drej <= 0.60);
            break;
        case 30: /* SpaWellness */
            score = ((1.0 - drej) * 0.40 + srv * 0.42 + wait * 0.18) * 10000.0;
            stress = (drej * 0.60 + rej * 0.40) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 31: /* SportsArena */
            score = (srv * 0.64 + wait * 0.20 + div * 0.16) * 10000.0;
            stress = (ns * 0.50 + rej * 0.50) * 10000.0;
            gate = (srv >= 0.22);
            break;
        case 32: /* MarathonRoute */
            score = (srv * 0.58 + (1.0 - drej) * 0.24 + div * 0.18) * 10000.0;
            stress = (drej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 33: /* CyclingRoute */
            score = (srv * 0.60 + div * 0.24 + (1.0 - drej) * 0.16) * 10000.0;
            stress = (drej * 0.50 + conf * 0.50) * 10000.0;
            gate = (srv >= 0.22);
            break;
        case 34: /* SurfBreak */
            score = ((1.0 - drej) * 0.42 + srv * 0.40 + div * 0.18) * 10000.0;
            stress = (drej * 0.65 + ns * 0.35) * 10000.0;
            gate = (srv >= 0.18);
            break;
        case 35: /* FishingVillage */
            score = (srv * 0.54 + div * 0.24 + (1.0 - conf) * 0.22) * 10000.0;
            stress = (conf * 0.55 + drej * 0.45) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 36: /* IslandHopping */
            score = (srv * 0.52 + div * 0.26 + (1.0 - drej) * 0.22) * 10000.0;
            stress = (drej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 37: /* LakeResort */
            score = (srv * 0.58 + div * 0.22 + wait * 0.20) * 10000.0;
            stress = (drej * 0.55 + rej * 0.45) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 38: /* HotSprings */
            score = ((1.0 - drej) * 0.38 + srv * 0.44 + wait * 0.18) * 10000.0;
            stress = (drej * 0.60 + rej * 0.40) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 39: /* HighlandCamp */
            score = ((1.0 - drej) * 0.44 + srv * 0.38 + div * 0.18) * 10000.0;
            stress = (drej * 0.65 + ns * 0.35) * 10000.0;
            gate = (drej <= 0.65);
            break;
        case 40: /* VillageCultureStay */
            score = (srv * 0.52 + div * 0.26 + (1.0 - conf) * 0.22) * 10000.0;
            stress = (conf * 0.60 + drej * 0.40) * 10000.0;
            gate = (srv >= 0.20);
            break;
        case 41: /* CraftWorkshop */
            score = (srv * 0.60 + div * 0.24 + wait * 0.16) * 10000.0;
            stress = (rej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.22);
            break;
        case 42: /* ArtGalleryDistrict */
            score = (srv * 0.62 + div * 0.24 + (1.0 - drej) * 0.14) * 10000.0;
            stress = (drej * 0.50 + rej * 0.50) * 10000.0;
            gate = (srv >= 0.24);
            break;
        case 43: /* ConferenceCentre */
            score = (srv * 0.64 + wait * 0.22 + div * 0.14) * 10000.0;
            stress = (rej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.25);
            break;
        case 44: /* UniversityTown */
            score = (srv * 0.62 + div * 0.24 + (1.0 - conf) * 0.14) * 10000.0;
            stress = (conf * 0.50 + rej * 0.50) * 10000.0;
            gate = (srv >= 0.24);
            break;
        case 45: /* PilgrimageRoute */
            score = ((1.0 - drej) * 0.40 + srv * 0.42 + div * 0.18) * 10000.0;
            stress = (drej * 0.60 + ns * 0.40) * 10000.0;
            gate = (srv >= 0.18);
            break;
        case 46: /* BorderCrossing */
            score = (srv * 0.64 + wait * 0.20 + div * 0.16) * 10000.0;
            stress = (rej * 0.55 + ns * 0.45) * 10000.0;
            gate = (srv >= 0.24);
            break;
        case 47: /* TouristInformationNetwork */
            score = (div * 0.44 + srv * 0.42 + (1.0 - ns) * 0.14) * 10000.0;
            stress = (ns * 0.50 + rej * 0.50) * 10000.0;
            gate = (div >= 0.01 || srv >= 0.25);
            break;
        case 48: /* EmergencyMedicalPoints */
            score = (srv * 0.66 + wait * 0.22 + (1.0 - ns) * 0.12) * 10000.0;
            stress = (drej * 0.50 + rej * 0.50) * 10000.0;
            gate = (srv >= 0.25);
            break;
        default: /* 49: WasteSanitationServices */
            score = (srv * 0.64 + div * 0.20 + (1.0 - drej) * 0.16) * 10000.0;
            stress = (drej * 0.65 + rej * 0.35) * 10000.0;
            gate = (srv >= 0.24);
            break;
    }

    ev.primary_score_bp = clamp_bp(score);
    ev.eco_stress_bp = clamp_bp(stress);
    ev.effective_throughput = srv + div * 0.65 + wait * 0.35;
    ev.domain_gate_passed = gate;
    return ev;
}

bool sy_verify_all_50_eco_domain_rules(const SyRegistry *reg) {
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        SyQuotaLedger l = {10000, 6100, 1300, 800, 700, 1100};
        if (!sy_ledger_is_balanced(&l)) return false;
        SyEcoDomainEval ev = sy_eval_ecosystem_domain_rule(&reg->ecosystems[e], &l, 450, 220);
        if (!isfinite(ev.primary_score_bp) || !isfinite(ev.eco_stress_bp)) return false;
        if (ev.primary_score_bp <= 0.0 || ev.primary_score_bp > 10000.0) return false;
    }
    return true;
}
