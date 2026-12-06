package docks

import (
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/demand"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
)

// CapacityLevel enumerates CAP_0..CAP_3.
type CapacityLevel int

const (
	CapTight CapacityLevel = iota
	CapBaseline
	CapExpanded
	CapAbundant
	NumCapacityLevels = 4
)

// DockState tracks stock, capacity, waiting demand, and independent ledgers for one dock-ecosystem.
type DockState struct {
	EcoID           int
	Capacity        int
	Available       int
	InUse           int
	WaitingDemand   int
	Withdrawn       int
	EmptyTicks      int
	FullTicks       int
	ImbalanceAccum  float64
	UserMovedUnits  int

	// Independent Demand Ledger components
	InitWaiting int
	Arrived     int
	Served      int
	Lost        int

	// Independent Available Vehicle Ledger components
	InitAvailable int
	Returned      int
	Restored      int
	Rented        int
	WithdrawnOut  int
	InternalIn    int
	InternalOut   int
}

// CapacityMultiplier returns synthetic dock capacity multiplier for CAP_0..CAP_3.
func CapacityMultiplier(capLvl CapacityLevel) float64 {
	switch capLvl {
	case CapTight:
		return 0.78
	case CapBaseline:
		return 1.00
	case CapExpanded:
		return 1.24
	case CapAbundant:
		return 1.50
	default:
		return 1.00
	}
}

// NewDockState initializes a dock-ecosystem state using a Beta fill fraction.
func NewDockState(g *rng.Xoshiro256pp, ecoID int, baseCap int, capLvl CapacityLevel, pol demand.PolicyID) DockState {
	mult := CapacityMultiplier(capLvl)
	capVal := int(float64(baseCap) * mult)
	if pol == demand.POL4HotspotDockExpand && (ecoID == 0 || ecoID == 1 || ecoID == 9 || ecoID == 20) {
		capVal = int(float64(capVal) * 1.35)
	}
	if capVal < 8 {
		capVal = 8
	}
	fill := g.NextBeta(2.4, 2.6)
	if pol == demand.POL4HotspotDockExpand && ecoID != 0 && ecoID != 1 && ecoID != 9 && ecoID != 20 {
		// Spreading stock to expanded hotspots leaves non-hotspot docks slightly leaner
		fill *= 0.85
	}
	avail := int(float64(capVal) * fill)
	if avail < 2 {
		avail = 2
	}
	if avail > capVal {
		avail = capVal
	}
	return DockState{
		EcoID:         ecoID,
		Capacity:      capVal,
		Available:     avail,
		InitAvailable: avail,
		InitWaiting:   0,
	}
}

// StepRentalsAndReturns processes arrivals, rentals, returns, empty/full rejections, and user-credit moves.
func (d *DockState) StepRentalsAndReturns(
	g *rng.Xoshiro256pp,
	td demand.TickDemand,
	disruption demand.DisruptionProfile,
	tick int,
	pol demand.PolicyID,
) {
	// 1. Arrivals enter waiting queue
	d.WaitingDemand += td.Arrivals
	d.Arrived += td.Arrivals

	// 2. Rentals: empty dock rejects rentals (lost demand)
	rentable := d.WaitingDemand
	if rentable > d.Available {
		rentable = d.Available
	}
	d.Available -= rentable
	d.InUse += rentable
	d.WaitingDemand -= rentable
	d.Rented += rentable
	d.Served += rentable

	// Unserved waiting demand is lost at end of tick (impatient riders)
	if d.WaitingDemand > 0 {
		d.Lost += d.WaitingDemand
		d.WaitingDemand = 0
	}

	// 3. Returns from in-use pool; full dock rejects returns
	desiredReturns := int(float64(d.InUse)*0.32*td.ReturnRate + 0.5)
	if desiredReturns > d.InUse {
		desiredReturns = d.InUse
	}
	freeSlots := d.Capacity - d.Available
	if freeSlots < 0 {
		freeSlots = 0
	}
	acceptedReturns := desiredReturns
	if acceptedReturns > freeSlots {
		acceptedReturns = freeSlots
	}
	d.InUse -= acceptedReturns
	d.Available += acceptedReturns
	d.Returned += acceptedReturns

	// 4. POL_7: User-credit self-rebalancing (cheap, random uneven participation)
	if pol == demand.POL7UserCreditMove && d.Available > 2 && d.Available < d.Capacity-1 {
		if g.NextFloat64() < 0.35 {
			delta := g.NextPoisson(0.9)
			if delta > d.Available-1 {
				delta = d.Available - 1
			}
			// Self-moved vehicles stay in system; modeled as neutral net transfer if balanced,
			// or slight local adjustment without double-counting rented/returned.
			d.UserMovedUnits += delta
		}
	}

	// 5. D7_TheftWave: withdraws vehicles from dock cluster 2
	if disruption == demand.D7TheftWave && tick >= 240 && tick < 270 && d.EcoID%6 == 2 && d.Available > 0 {
		stolen := 1
		if stolen > d.Available {
			stolen = d.Available
		}
		d.Available -= stolen
		d.Withdrawn += stolen
		d.WithdrawnOut += stolen
	}

	// 6. Track empty/full ticks and imbalance ratio
	if d.Available == 0 {
		d.EmptyTicks++
	}
	if d.Available >= d.Capacity {
		d.FullTicks++
	}
	target := float64(d.Capacity) * 0.50
	diff := float64(d.Available) - target
	if diff < 0 {
		diff = -diff
	}
	d.ImbalanceAccum += diff / float64(d.Capacity)
}

// DemandLedgerResidual returns initial + arrived - (served + lost + final_waiting). Must be 0.
func (d *DockState) DemandLedgerResidual() int {
	lhs := d.InitWaiting + d.Arrived
	rhs := d.Served + d.Lost + d.WaitingDemand
	return lhs - rhs
}

// VehicleLedgerResidual returns initial + returned + restored + internal_in - (rented + withdrawn + internal_out + final_available). Must be 0.
func (d *DockState) VehicleLedgerResidual() int {
	lhs := d.InitAvailable + d.Returned + d.Restored + d.InternalIn
	rhs := d.Rented + d.WithdrawnOut + d.InternalOut + d.Available
	return lhs - rhs
}
