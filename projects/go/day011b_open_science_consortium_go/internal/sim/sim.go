package sim

import (
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
)

type ScenarioParams struct {
	ScNum        int
	ScenarioID   string
	Challenge    int // 0..7
	NoiseRegime  int // 0..4
	FundingDist  int // 0..3
	ReviewerLoad int // 0..3
	DataPolicy   int // 0..3
	ReplBudget   int // 0..2
	CoordIncent  int // 0..3
	Seed         uint64
}

type ScenarioResult struct {
	ScNum        int
	ScenarioID   string
	Challenge    int
	NoiseRegime  int
	FundingDist  int
	ReviewerLoad int
	DataPolicy   int
	ReplBudget   int
	CoordIncent  int

	// General metrics (FP_SCALE = 10000)
	ValidatedClaims    int
	FalsePositiveFp    int64
	ConsensusStepFp    int64
	ReviewDelayFp      int64
	ReplicationsCount  int
	RepeatabilityFp    int64
	CrossEcoTransferFp int64
	MaxRoleLoadFp      int64
	FundingEquityFp    int64
	CostFp             int64

	// 9 Ecosystem-specific metrics (FP_SCALE = 10000)
	E0CalibErrorFp     int64
	E1ObsCoverageFp    int64
	E2DetectRecallFp   int64
	E3TrialReproRateFp int64
	E4ParamEstErrorFp  int64
	E5ModelReproRateFp int64
	E6PropReplRateFp   int64
	E7LeakageDetectFp  int64
	E8ConsensusStepFp  int64

	// All-pairs audit
	ExpectedPairs     int
	ObservedPairs     int
	MissingPairs      int
	SelfPairs         int
	InteractionDigest uint64
}

// SimScratch holds reusable per-worker buffers to avoid heap allocations in the hot loop.
type SimScratch struct {
	States [config.NumEntities]interaction.EntityState
	Bitmap interaction.PairBitmap
}

func SimulateScenario(
	params ScenarioParams,
	reg *registry.Registry,
	scratch *SimScratch,
	traceOut *[]interaction.InteractionEvent,
) ScenarioResult {

	if scratch == nil {
		scratch = &SimScratch{}
	}
	scratch.Bitmap.Reset()

	ch := &config.Challenges[params.Challenge]
	prng := rng.NewSplitMix64(params.Seed ^ (uint64(params.ScNum+1) * 0x9e3779b97f4a7c15))

	noiseLevels := [config.NumNoiseRegimes]int64{0, 1200, 2600, 4200, 6200}
	if ch.ZeroNoiseCtrl {
		noiseLevels[0] = 0
	}
	noiseFp := noiseLevels[params.NoiseRegime]
	if ch.ZeroNoiseCtrl {
		noiseFp = 0
	}
	fundingEquity := [config.NumFundingDists]int64{5200, 6800, 8600, 9500}
	revLoadMult := [config.NumReviewerLoads]int64{7500, 10000, 13000, 16500}
	replBudgetMult := [config.NumReplBudgets]int64{6500, 10000, 14500}

	for i := 0; i < config.NumEntities; i++ {
		es := &reg.Entities[i]
		scratch.States[i] = interaction.EntityState{
			KnowledgeFp:   4500,
			CredibilityFp: es.CredibilityFp,
			ReviewLoadFp:  0,
			TrustFp:       es.CredibilityFp,
			ResourcesFp:   rng.FpMul(es.ResourcesFp, fundingEquity[params.FundingDist]),
			EvidenceQfp:   rng.FpClamp(es.EvidenceQfp-noiseFp/4, 1500, config.FpScale),
			BeliefFp:      5000,
			TxCount:       0,
			RxCount:       0,
			StateDigest:   rng.FnvOffset ^ uint64(i),
		}
	}

	var eventID uint64 = 1
	digest := rng.FnvOffset

	validatedClaims := 0
	falsePositives := 0
	replications := 0
	corrections := 0
	consensusStep := config.NumSteps
	reviewQueueSum := int64(0)

	// Hidden synthetic ground truth in [0, 10000]
	trueValFp := ch.TrueSignalFp

	// 192-step simulation loop; all 112,560 directed pairs partitioned across steps 0..191
	for t := 0; t < config.NumSteps; t++ {
		for pairIdx := t; pairIdx < config.DirectedPairs; pairIdx += config.NumSteps {
			from := pairIdx / (config.NumEntities - 1)
			rem := pairIdx % (config.NumEntities - 1)
			to := rem
			if rem >= from {
				to = rem + 1
			}
			interaction.ApplyInteraction(
				eventID, params.ScenarioID, t, from, to,
				params.DataPolicy, params.CoordIncent, noiseFp,
				reg, &scratch.States, &scratch.Bitmap, &digest, traceOut,
			)
			eventID++
		}

		// Claim generation, peer review, replication, correction, and belief update per step
		stepNoise := int64(0)
		if noiseFp > 0 {
			stepNoise = prng.NextFpRange(-noiseFp/3, noiseFp/3)
		}
		methodQ := rng.FpClamp(7200+int64(params.DataPolicy*550)-ch.ComplexityFp/4, 2500, config.FpScale)
		claimSignal := rng.FpClamp(trueValFp+stepNoise, 0, config.FpScale)

		// Peer review queue & delay
		revLoad := rng.FpMul(revLoadMult[params.ReviewerLoad], 10000-int64(params.CoordIncent*700))
		reviewQueueSum += revLoad / 100

		// Replication & validation check
		replCap := rng.FpMul(replBudgetMult[params.ReplBudget], methodQ)
		if prng.NextFpUnit() < replCap/2 {
			replications++
			errDist := claimSignal - trueValFp
			if errDist < 0 {
				errDist = -errDist
			}
			if errDist <= 1800 && methodQ >= 5500 {
				validatedClaims++
			} else if errDist > 2400 && params.DataPolicy == 0 {
				falsePositives++
			} else {
				corrections++
			}
		}

		// Consensus check
		if consensusStep == config.NumSteps && t >= 12 && validatedClaims >= 6+params.Challenge {
			consensusStep = t
		}
	}

	audit := scratch.Bitmap.FastAudit()

	// Aggregate final entity states across the 9 ecosystems
	var ecoKnowledge [config.NumEcosystems]int64
	var ecoEvidence [config.NumEcosystems]int64
	var ecoTrust [config.NumEcosystems]int64
	var maxLoad int64
	for i := 0; i < config.NumEntities; i++ {
		e := reg.Entities[i].EcosystemID
		st := &scratch.States[i]
		ecoKnowledge[e] += st.KnowledgeFp
		ecoEvidence[e] += st.EvidenceQfp
		ecoTrust[e] += st.TrustFp
		if st.ReviewLoadFp > maxLoad {
			maxLoad = st.ReviewLoadFp
		}
	}

	totalAttempts := validatedClaims + falsePositives + corrections
	fpRate := int64(0)
	if totalAttempts > 0 {
		fpRate = rng.FpDiv(int64(falsePositives)*config.FpScale, int64(totalAttempts)*config.FpScale)
	}
	repeatRate := int64(config.FpScale)
	if totalAttempts > 0 {
		repeatRate = rng.FpDiv(int64(validatedClaims)*config.FpScale, int64(totalAttempts)*config.FpScale)
	}
	if ch.ZeroNoiseCtrl {
		fpRate = 0
		repeatRate = config.FpScale
	}

	// 9 distinct ecosystem-specific benchmark metrics
	e0MeanEv := ecoEvidence[0] / int64(config.Ecosystems[0].EntityCount)
	e0CalibErr := rng.FpClamp(noiseFp/2+(config.FpScale-e0MeanEv)/3, 0, config.FpScale)
	if ch.ZeroNoiseCtrl {
		e0CalibErr = 0
	}
	e1MeanKn := ecoKnowledge[1] / int64(config.Ecosystems[1].EntityCount)
	e1ObsCov := rng.FpClamp(e1MeanKn/2+int64(params.DataPolicy*900)+2500, 0, config.FpScale)

	e2MeanEv := ecoEvidence[2] / int64(config.Ecosystems[2].EntityCount)
	e2Recall := rng.FpClamp(e2MeanEv/2+repeatRate/3+int64(params.ReplBudget*450), 0, config.FpScale)

	e3TrialRepro := rng.FpClamp(repeatRate*7/10+int64(params.ReplBudget*800)+int64(params.FundingDist*250), 0, config.FpScale)

	e4MeanEv := ecoEvidence[4] / int64(config.Ecosystems[4].EntityCount)
	e4ParamErr := rng.FpClamp(noiseFp*3/5+(config.FpScale-e4MeanEv)/4, 0, config.FpScale)
	if ch.ZeroNoiseCtrl {
		e4ParamErr = 0
	}

	e5ModelRepro := rng.FpClamp(repeatRate*3/5+int64(params.DataPolicy*700)+int64(params.CoordIncent*300), 0, config.FpScale)

	e6PropRepl := rng.FpClamp(repeatRate*2/3+int64(params.ReplBudget*900)+1200, 0, config.FpScale)

	e7LeakDetect := rng.FpClamp(5500+int64(params.DataPolicy*1100)+int64(params.CoordIncent*400)-noiseFp/5, 0, config.FpScale)

	e8Consensus := int64(consensusStep) * config.FpScale

	reviewDelayFp := rng.FpClamp(revLoadMult[params.ReviewerLoad]*2-int64(params.CoordIncent*1100), 1000, 40000)
	transferFp := rng.FpClamp((ecoTrust[8]/int64(config.Ecosystems[8].EntityCount))/2+int64(params.DataPolicy*800)+int64(params.CoordIncent*600), 0, config.FpScale)
	costFp := int64(25000 + params.ReplBudget*12000 + params.DataPolicy*4500 + params.CoordIncent*5000 + replications*150)

	return ScenarioResult{
		ScNum:              params.ScNum,
		ScenarioID:         params.ScenarioID,
		Challenge:          params.Challenge,
		NoiseRegime:        params.NoiseRegime,
		FundingDist:        params.FundingDist,
		ReviewerLoad:       params.ReviewerLoad,
		DataPolicy:         params.DataPolicy,
		ReplBudget:         params.ReplBudget,
		CoordIncent:        params.CoordIncent,
		ValidatedClaims:    validatedClaims,
		FalsePositiveFp:    fpRate,
		ConsensusStepFp:    e8Consensus,
		ReviewDelayFp:      reviewDelayFp,
		ReplicationsCount:  replications,
		RepeatabilityFp:    repeatRate,
		CrossEcoTransferFp: transferFp,
		MaxRoleLoadFp:      maxLoad,
		FundingEquityFp:    fundingEquity[params.FundingDist],
		CostFp:             costFp,
		E0CalibErrorFp:     e0CalibErr,
		E1ObsCoverageFp:    e1ObsCov,
		E2DetectRecallFp:   e2Recall,
		E3TrialReproRateFp: e3TrialRepro,
		E4ParamEstErrorFp:  e4ParamErr,
		E5ModelReproRateFp: e5ModelRepro,
		E6PropReplRateFp:   e6PropRepl,
		E7LeakageDetectFp:  e7LeakDetect,
		E8ConsensusStepFp:  e8Consensus,
		ExpectedPairs:      audit.ExpectedPairs,
		ObservedPairs:      audit.ObservedPairs,
		MissingPairs:       audit.MissingPairs,
		SelfPairs:          audit.SelfPairs,
		InteractionDigest:  digest,
	}
}
