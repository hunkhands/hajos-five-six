import Mathlib.Combinatorics.SimpleGraph.Coloring.Vertex
import Mathlib.Tactic

/-! Four-color gluing across two vertices. The remaining vertices have a
three-coloring in which a particular color misses their common neighborhood. -/

namespace HajosSearch.DominatingEdge

private def palette (c : Fin 3) (seesX : Bool) : Fin 4 :=
  if c = 0 then (if seesX then 1 else 0) else if c = 1 then 2 else 3

private theorem distinct_palettes :
    ∀ (a b : Fin 3) (p q : Bool), a ≠ b → palette a p ≠ palette b q := by decide

private theorem adjacent_to_x : ∀ c : Fin 3, palette c true ≠ 0 := by decide

private theorem adjacent_to_y :
    ∀ (c : Fin 3) (p : Bool), (p = true → c ≠ 0) → palette c p ≠ 1 := by decide

/-- The three-color assignment can have arbitrary values at the two removed vertices. -/
theorem fourColorable_of_missing_common_color {V : Type*} (G : SimpleGraph V)
    (x y : V) (hxy : x ≠ y) (c : V → Fin 3)
    (proper : ∀ u v, u ≠ x → u ≠ y → v ≠ x → v ≠ y → G.Adj u v → c u ≠ c v)
    (missing : ∀ v, G.Adj x v → G.Adj y v → c v ≠ 0) : G.Colorable 4 := by
  classical
  let outside (v : V) : Fin 4 := palette (c v) (decide (G.Adj x v))
  let paint (v : V) : Fin 4 := if v = x then 0 else if v = y then 1 else outside v
  have awayX (v : V) (h : G.Adj x v) : outside v ≠ 0 := by
    simpa [outside, h] using adjacent_to_x (c v)
  have awayY (v : V) (h : G.Adj y v) : outside v ≠ 1 := by
    apply adjacent_to_y
    intro hx
    exact missing v (of_decide_eq_true hx) h
  refine ⟨SimpleGraph.Coloring.mk paint ?_⟩
  intro u v huv
  by_cases ux : u = x
  · subst u
    have vx : v ≠ x := huv.ne.symm
    by_cases vy : v = y
    · simp [paint, vy, hxy.symm]
    · simpa [paint, vx, vy] using (awayX v huv).symm
  by_cases uy : u = y
  · subst u
    have vy : v ≠ y := huv.ne.symm
    by_cases vx : v = x
    · simp [paint, vx, hxy.symm]
    · simpa [paint, ux, vx, vy] using (awayY v huv).symm
  by_cases vx : v = x
  · subst v
    simpa [paint, ux, uy] using awayX u huv.symm
  by_cases vy : v = y
  · subst v
    simpa [paint, ux, uy, hxy.symm] using awayY u huv.symm
  simpa [paint, ux, uy, vx, vy, outside] using
    distinct_palettes (c u) (c v) (decide (G.Adj x u)) (decide (G.Adj x v))
      (proper u v ux uy vx vy huv)

/-- The missing-color argument also works when a hub is an independent set.
In the one-exception configuration take one side to consist of the first
endpoint and its unique undominated vertex, and the other of the second endpoint. -/
theorem fourColorable_of_two_independent_hubs {V : Type*} (G : SimpleGraph V)
    (A B : Set V)
    (indA : ∀ u ∈ A, ∀ v ∈ A, ¬ G.Adj u v)
    (indB : ∀ u ∈ B, ∀ v ∈ B, ¬ G.Adj u v) (c : V → Fin 3)
    (proper : ∀ u v, u ∉ A → u ∉ B → v ∉ A → v ∉ B → G.Adj u v → c u ≠ c v)
    (missing : ∀ v, (∃ a ∈ A, G.Adj a v) → (∃ b ∈ B, G.Adj b v) → c v ≠ 0) :
    G.Colorable 4 := by
  classical
  let sees (v : V) := ∃ a ∈ A, G.Adj a v
  let out (v : V) : Fin 4 := palette (c v) (decide (sees v))
  let paint (v : V) : Fin 4 := if v ∈ A then 0 else if v ∈ B then 1 else out v
  have avoidA (v : V) (hv : sees v) : out v ≠ 0 := by
    simpa [out, hv] using adjacent_to_x (c v)
  have avoidB (v : V) (hv : ∃ b ∈ B, G.Adj b v) : out v ≠ 1 := by
    apply adjacent_to_y
    intro h
    exact missing v (of_decide_eq_true h) hv
  refine ⟨SimpleGraph.Coloring.mk paint ?_⟩
  intro u v h
  by_cases ua : u ∈ A <;> by_cases va : v ∈ A
  · exact (indA u ua v va h).elim
  · by_cases vb : v ∈ B
    · simp [paint, ua, va, vb]
    · simpa [paint, ua, va, vb] using (avoidA v ⟨u, ua, h⟩).symm
  · by_cases ub : u ∈ B
    · simp [paint, ua, ub, va]
    · simpa [paint, ua, ub, va] using avoidA u ⟨v, va, h.symm⟩
  · by_cases ub : u ∈ B <;> by_cases vb : v ∈ B
    · exact (indB u ub v vb h).elim
    · simpa [paint, ua, ub, va, vb] using (avoidB v ⟨u, ub, h⟩).symm
    · simpa [paint, ua, ub, va, vb] using avoidB u ⟨v, vb, h.symm⟩
    · simpa [paint, out, ua, ub, va, vb] using
        distinct_palettes (c u) (c v) (decide (sees u)) (decide (sees v))
          (proper u v ua ub va vb h)

end HajosSearch.DominatingEdge
