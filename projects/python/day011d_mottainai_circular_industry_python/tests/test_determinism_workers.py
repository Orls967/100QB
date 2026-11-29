"""Unit tests for deterministic PRNG and worker parity across 1/2/4/8 workers."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from config import MASTER_SEED
from main import hash_worker_run
from rng import DeterministicRNG, fnv1a_text, scenario_seed


class TestDeterminismWorkers(unittest.TestCase):
    def test_rng_reproducibility(self) -> None:
        r1 = DeterministicRNG(MASTER_SEED)
        r2 = DeterministicRNG(MASTER_SEED)
        seq1 = [r1.next_u64() for _ in range(16)]
        seq2 = [r2.next_u64() for _ in range(16)]
        self.assertEqual(seq1, seq2)
        self.assertNotEqual(scenario_seed(MASTER_SEED, 0), scenario_seed(MASTER_SEED, 1))
        self.assertEqual(fnv1a_text("mottainai"), fnv1a_text("mottainai"))

    def test_worker_parity_1_2_4_8_small(self) -> None:
        h1 = hash_worker_run(1, small=True)
        h2 = hash_worker_run(2, small=True)
        h4 = hash_worker_run(4, small=True)
        h8 = hash_worker_run(8, small=True)
        self.assertEqual(h1, h2)
        self.assertEqual(h2, h4)
        self.assertEqual(h4, h8)


if __name__ == "__main__":
    unittest.main()
