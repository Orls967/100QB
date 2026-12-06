package workload

import (
	"math"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/rng"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/tariff"
)

// DispatchResult summarizes one tick of DispatchWorkloadsByCapacity across 10 clusters.
type DispatchResult struct {
	Arrived             int64
	Completed           int64
	Dropped             int64
	MigratedUnits       int64
	LatViolations       int64
	WaitTickSum         float64
	LinkUtilSum         float64
	CompletedPerCluster [registry.NumClusters]int64
}

// RuleScore computes the priority score for operating rules RULE_0..RULE_5.
func RuleScore(rule uint8, latQueue, batchQueue int64, temp, tariffPrice, backupFrac float64) float64 {
	switch rule {
	case 0: // RULE_0_LatencyFirst
		return 2.4*float64(latQueue) + 0.5*float64(batchQueue)
	case 1: // RULE_1_CostFirst
		return (1.0/math.Max(tariffPrice, 1.0))*120.0 + 0.6*float64(latQueue+batchQueue)
	case 2: // RULE_2_CoolingFirst
		return math.Max(0.0, 85.0-temp)*1.5 + 0.7*float64(latQueue)
	case 3: // RULE_3_ReliabilityFirst
		return backupFrac*80.0 + 1.4*float64(latQueue) + 0.4*float64(batchQueue)
	case 4: // RULE_4_ThermalAwareMigration
		return math.Max(0.0, 90.0-temp)*1.8 + 0.9*float64(latQueue+batchQueue)
	case 5: // RULE_5_AdaptiveBudgetQueue
		return 1.3*float64(latQueue) + 0.8*float64(batchQueue) - 0.5*tariffPrice
	default:
		return float64(latQueue + batchQueue)
	}
}

// RegimeLambda returns synthetic Poisson arrival mean and latency-sensitive share for LOAD_0..LOAD_8.
func RegimeLambda(regime uint8, tick int, cluster int) (lambda float64, latShare float64) {
	phase := (tick + cluster*9) % 210
	switch regime {
	case 0: // LOAD_0_LowSteady
		return 18.0, 0.35
	case 1: // LOAD_1_HighSteady
		return 36.0, 0.40
	case 2: // LOAD_2_DailyBatchWave
		w := 0.5 + 0.5*math.Sin(2.0*math.Pi*float64(phase)/210.0)
		return 16.0 + 26.0*w, 0.25
	case 3: // LOAD_3_ShortSpikes
		if (phase >= 40 && phase < 58) || (phase >= 140 && phase < 158) {
			return 52.0, 0.45
		}
		return 20.0, 0.35
	case 4: // LOAD_4_RightTailBurst
		return 24.0, 0.38
	case 5: // LOAD_5_LatencyDominant
		return 28.0, 0.72
	case 6: // LOAD_6_BatchDominant
		return 30.0, 0.22
	case 7: // LOAD_7_DelayedPulse
		p2 := (phase + 35) % 210
		if p2 >= 95 && p2 < 130 {
			return 44.0, 0.30
		}
		return 21.0, 0.35
	case 8: // LOAD_8_ClusterCorrelated
		if cluster <= 2 {
			return 42.0, 0.45
		}
		return 17.0, 0.32
	default:
		return 22.0, 0.35
	}
}

// DispatchWorkloadsByCapacity executes workload arrivals, queueing, cross-hall migration, and completion.
func DispatchWorkloadsByCapacity(
	prng *rng.Xoshiro256PP,
	tick int,
	loadRegime uint8,
	tariffRegime uint8,
	disruption uint8,
	rule uint8,
	pol tariff.PolicyConfig,
	baseComputeCap [registry.NumClusters]int64,
	latQueue *[registry.NumClusters]int64,
	batchQueue *[registry.NumClusters]int64,
	hallTemp *[registry.NumClusters]float64,
	throttleFrac *[registry.NumClusters]float64,
	backupFrac float64,
) DispatchResult {
	var res DispatchResult
	maxQueue := int64(260)
	linkCap := int64(36)
	if disruption == 6 { // D6_MigrationLinkDegraded (-30%)
		linkCap = 25
	}

	// 1. Arrivals across 10 clusters
	for c := 0; c < registry.NumClusters; c++ {
		lam, latShare := RegimeLambda(loadRegime, tick, c)
		if loadRegime == 4 && prng.Float64() < 0.12 {
			lam *= 1.0 + 0.6*prng.LogNormal(0.0, 0.45)
		}
		if disruption == 4 && tick >= 120 && tick < 170 { // D4_WorkloadBurst
			lam *= 1.55
		}
		arr := prng.Poisson(lam)
		if arr < 0 {
			arr = 0
		}
		// Categorical split between latency-sensitive and batch
		latW := latShare
		if pol.PredictiveHorizon && prng.Float64() < 0.08 {
			// POL_6 overhead/stale forecast slight queue inflation
			arr += 1
		}
		latArr := int64(math.Round(float64(arr) * latW))
		if latArr > arr {
			latArr = arr
		}
		batchArr := arr - latArr
		latQueue[c] += latArr
		batchQueue[c] += batchArr
		res.Arrived += arr
	}

	// 2. POL_3_HotHallMigration (or RULE_4_ThermalAwareMigration): internal transfer from hot halls to cooler neighbors
	if pol.MigrateHotHall || rule == 4 {
		thresh := 68.0
		if pol.MigrateHotHall {
			thresh = 48.0
		}
		for c := 0; c < registry.NumClusters; c++ {
			if hallTemp[c] > thresh && (latQueue[c]+batchQueue[c]) > 8 {
				nb1 := (c + 1) % registry.NumClusters
				nb2 := (c + 2) % registry.NumClusters
				target := nb1
				if hallTemp[nb2] < hallTemp[nb1] {
					target = nb2
				}
				if hallTemp[target]+1.0 < hallTemp[c] || pol.MigrateHotHall {
					want := (latQueue[c]+batchQueue[c])/2 + 6
					if want > linkCap {
						want = linkCap
					}
					moveBatch := want
					if moveBatch > batchQueue[c] {
						moveBatch = batchQueue[c]
					}
					batchQueue[c] -= moveBatch
					batchQueue[target] += moveBatch
					rem := want - moveBatch
					if rem > latQueue[c] {
						rem = latQueue[c]
					}
					latQueue[c] -= rem
					latQueue[target] += rem
					moved := moveBatch + rem
					res.MigratedUnits += moved
					res.LinkUtilSum += float64(moved) / float64(linkCap)
					// Migration adds slight latency wait
					res.WaitTickSum += float64(moved) * 0.35
				}
			}
		}
	}

	// 3. Dispatch & drop per cluster
	for c := 0; c < registry.NumClusters; c++ {
		capC := baseComputeCap[c]
		if disruption == 8 && tick >= 420 && tick < 630 { // D8_MaintenanceWindowClash
			if c%2 == 0 {
				capC = (capC * 75) / 100
			}
		}
		// Apply thermal throttling
		effMult := 1.0 - throttleFrac[c]
		if effMult < 0.25 {
			effMult = 0.25
		}
		effCap := int64(math.Floor(float64(capC) * effMult))
		if pol.PredictiveHorizon {
			// POL_6 predictive horizon smooths dispatch (+5% effective throughput, -2 overhead)
			effCap = effCap + effCap/20 - 1
			if effCap < 1 {
				effCap = 1
			}
		}

		// Latency-sensitive jobs dispatched first unless RULE_1_CostFirst during high tariff
		tPrice := float64(tariff.TickTariff(tariffRegime, disruption, tick, c))
		_ = RuleScore(rule, latQueue[c], batchQueue[c], hallTemp[c], tPrice, backupFrac)

		latDone := latQueue[c]
		if latDone > effCap {
			latDone = effCap
		}
		latQueue[c] -= latDone
		remCap := effCap - latDone

		// POL_1_BatchTariffShift holds back part of batch queue during expensive tariff windows
		batchCap := remCap
		if pol.ShiftBatchToCheap && !tariff.IsCheapWindow(tariffRegime, disruption, tick, c) {
			batchCap = remCap / 4
		}
		batchDone := batchQueue[c]
		if batchDone > batchCap {
			batchDone = batchCap
		}
		batchQueue[c] -= batchDone

		completed := latDone + batchDone
		res.Completed += completed
		res.CompletedPerCluster[c] = completed

		// Queue wait & SLA violations
		qRem := latQueue[c] + batchQueue[c]
		res.WaitTickSum += float64(qRem) * 0.08
		if latQueue[c] > 12 {
			res.LatViolations += latQueue[c] - 12
		}

		// Drop overflow above maxQueue
		if qRem > maxQueue {
			excess := qRem - maxQueue
			dropB := excess
			if dropB > batchQueue[c] {
				dropB = batchQueue[c]
			}
			batchQueue[c] -= dropB
			dropL := excess - dropB
			if dropL > latQueue[c] {
				dropL = latQueue[c]
			}
			latQueue[c] -= dropL
			res.Dropped += dropB + dropL
			res.LatViolations += dropL
		}
	}

	return res
}
