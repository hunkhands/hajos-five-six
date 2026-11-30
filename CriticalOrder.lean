import Mathlib.Combinatorics.Pigeonhole
import Mathlib.Combinatorics.SimpleGraph.Coloring.Vertex

/-!
If deleting a vertex permits a coloring with k colors, an independence bound a
limits the original order to k*a+1. This is the reduction to orders 14–16 for
a minimal six-chromatic counterexample with independence number three.
-/

open SimpleGraph Finset

namespace HajosSearch

theorem order_le_of_colorable_deletion {V : Type*} [Fintype V] (G : SimpleGraph V)
    (x : V) {a k : ℕ} (small : G.indepNum ≤ a)
    (colorable : (G.induce {v | v ≠ x}).Colorable k) :
    Fintype.card V ≤ k * a + 1 := by
  classical
  let U := {v : V // v ≠ x}
  obtain ⟨C⟩ := colorable
  have cardU : Fintype.card U = Fintype.card V - 1 := by
    change Fintype.card {v : V // ¬ v = x} = _
    rw [Fintype.card_subtype_compl, Fintype.card_subtype_eq]
  by_contra! large
  have too_many : Fintype.card (Fin k) * a < Fintype.card U := by
    rw [cardU, Fintype.card_fin]
    omega
  obtain ⟨color, crowded⟩ := Fintype.exists_lt_card_fiber_of_mul_lt_card
    (fun v : U => C v) too_many
  let fiber : Finset U := univ.filter (fun v : U => C v = color)
  let inc : U ↪ V := ⟨Subtype.val, Subtype.val_injective⟩
  have independent : G.IsIndepSet (fiber.map inc : Finset V) := by
    intro v hv w hw _ adjacent
    obtain ⟨v', hv', rfl⟩ := Finset.mem_map.mp hv
    obtain ⟨w', hw', rfl⟩ := Finset.mem_map.mp hw
    have hvcol : C v' = color := (Finset.mem_filter.mp hv').2
    have hwcol : C w' = color := (Finset.mem_filter.mp hw').2
    exact C.valid (show (G.induce {v | v ≠ x}).Adj v' w' from adjacent)
      (hvcol.trans hwcol.symm)
  have at_most := independent.card_le_indepNum.trans small
  rw [Finset.card_map] at at_most
  exact (Nat.not_lt_of_ge at_most) crowded

end HajosSearch
