package treehash

import (
	"encoding/binary"
	"fmt"
)

const (
	// Offset64 is the standard FNV-1a 64-bit offset basis.
	Offset64 uint64 = 14695981039346656037
	// Prime64 is the standard FNV-1a 64-bit prime.
	Prime64 uint64 = 1099511628211
)

// UpdateBytes updates an FNV-1a 64-bit digest with a byte slice without heap allocation.
func UpdateBytes(h uint64, b []byte) uint64 {
	for _, c := range b {
		h ^= uint64(c)
		h *= Prime64
	}
	return h
}

// CombineDigests folds an ordered slice of 64-bit digests using big-endian 8-byte encoding.
func CombineDigests(digests []uint64) uint64 {
	h := Offset64
	var buf [8]byte
	for _, d := range digests {
		binary.BigEndian.PutUint64(buf[:], d)
		h = UpdateBytes(h, buf[:])
	}
	return h
}

// CombineThree folds the Layer A, Layer B, and Layer C digests into the final 16-hex grid checksum.
func CombineThree(layerA, layerB, layerC uint64) string {
	h := CombineDigests([]uint64{layerA, layerB, layerC})
	return fmt.Sprintf("%016x", h)
}
