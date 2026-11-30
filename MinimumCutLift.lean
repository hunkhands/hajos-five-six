import Mathlib.Data.Finset.Basic
import Lean.Elab.Tactic.Omega

/-!
# Expanding a contracted minimum cut

A list of endpoint pairs represents undirected edges with multiplicity.
Contracting a shore amounts to testing cuts that keep that shore on one
side. The final theorem transfers a lower bound for those cuts to every
cut separating a specified vertex from both endpoints of a target edge.
-/

namespace HajosSearch

variable {V : Type*} [DecidableEq V]

/-- The contribution of one edge to a cut. -/
def crossing (edge : V × V) (shore : Finset V) : ℕ :=
  if edge.1 ∈ shore then (if edge.2 ∈ shore then 0 else 1)
  else if edge.2 ∈ shore then 1 else 0

/-- The size of an edge boundary, counting parallel copies. -/
def boundary : List (V × V) → Finset V → ℕ
  | [], _ => 0
  | edge :: rest, shore => crossing edge shore + boundary rest shore

private theorem crossing_differences (edge : V × V) (S A : Finset V) :
    crossing edge (S \ A) + crossing edge (A \ S) ≤ crossing edge S + crossing edge A := by
  obtain ⟨u, v⟩ := edge
  by_cases us : u ∈ S <;> by_cases ua : u ∈ A <;>
    by_cases vs : v ∈ S <;> by_cases va : v ∈ A <;>
    simp [crossing, us, ua, vs, va]

theorem boundary_differences (edges : List (V × V)) (S A : Finset V) :
    boundary edges (S \ A) + boundary edges (A \ S) ≤ boundary edges S + boundary edges A := by
  induction edges with
  | nil => simp [boundary]
  | cons edge rest ih =>
    simp only [boundary]
    have h := crossing_differences edge S A
    omega

/-- A lower bound on separating cuts survives expansion of a minimum shore
that excludes the center. The two target endpoints may lie on different sides. -/
theorem minimumCutLift (edges : List (V × V)) (A : Finset V) (x p q : V) (k : ℕ)
    (hxA : x ∉ A)
    (minimum : ∀ T : Finset V, T.Nonempty → x ∉ T → boundary edges A ≤ boundary edges T)
    (contracted : ∀ T : Finset V, x ∈ T → p ∉ T → q ∉ T →
      (Disjoint T A ∨ A ⊆ T) → k ≤ boundary edges T)
    (S : Finset V) (hx : x ∈ S) (hp : p ∉ S) (hq : q ∉ S) :
    k ≤ boundary edges S := by
  by_cases intact : A ⊆ S
  · exact contracted S hx hp hq (Or.inr intact)
  · have nonempty : (A \ S).Nonempty := Finset.sdiff_nonempty.mpr intact
    have outside : x ∉ A \ S := fun h => hxA (Finset.mem_sdiff.mp h).1
    have lower := minimum (A \ S) nonempty outside
    have fixed := contracted (S \ A) (Finset.mem_sdiff.mpr ⟨hx, hxA⟩)
      (fun h => hp (Finset.mem_sdiff.mp h).1)
      (fun h => hq (Finset.mem_sdiff.mp h).1) (Or.inl Finset.sdiff_disjoint)
    have bounds := boundary_differences edges S A
    omega

/-- Every edge touching T has its opposite end inside A. -/
def sealed (edges : List (V × V)) (T A : Finset V) : Prop :=
  ∀ e ∈ edges, (e.1 ∈ T → e.2 ∈ A) ∧ (e.2 ∈ T → e.1 ∈ A)

private theorem filling_sealed (edges : List (V × V)) (S A : Finset V)
    (no_exit : sealed edges (A \ S) A) :
    boundary edges (S ∪ A) ≤ boundary edges S := by
  induction edges with
  | nil => simp [boundary]
  | cons e es ih =>
    have no_crossing := no_exit e (by simp)
    have rest := ih (fun f hf => no_exit f (List.mem_cons_of_mem _ hf))
    have one : crossing e (S ∪ A) ≤ crossing e S := by
      obtain ⟨a,b⟩ := e
      by_cases as' : a ∈ S <;> by_cases aa : a ∈ A <;>
        by_cases bs : b ∈ S <;> by_cases ba : b ∈ A <;>
        simp_all [crossing]
    simp only [boundary]
    omega

/-- A contraction is also safe if every smaller-boundary subset of the
contracted shore is sealed within it. For the three-edge cut in the paper
such a nonempty subset is a degree-two singleton with no boundary edge. -/
theorem sealedCutLift (edges : List (V × V)) (A : Finset V) (x p q : V) (k : ℕ)
    (hxA : x ∉ A) (target : (p,q) ∈ edges) (survives : p ∉ A ∨ q ∉ A)
    (protect : ∀ T : Finset V, T ⊆ A → boundary edges T < boundary edges A → sealed edges T A)
    (contracted : ∀ T : Finset V, x ∈ T → p ∉ T → q ∉ T →
      (Disjoint T A ∨ A ⊆ T) → k ≤ boundary edges T)
    (S : Finset V) (hx : x ∈ S) (hp : p ∉ S) (hq : q ∉ S) :
    k ≤ boundary edges S := by
  by_contra! bad
  have lower := contracted (S \ A) (Finset.mem_sdiff.mpr ⟨hx, hxA⟩)
    (fun h => hp (Finset.mem_sdiff.mp h).1)
    (fun h => hq (Finset.mem_sdiff.mp h).1) (Or.inl Finset.sdiff_disjoint)
  have bounds := boundary_differences edges S A
  have smaller : boundary edges (A \ S) < boundary edges A := by omega
  have no_crossing := protect (A \ S) Finset.sdiff_subset smaller
  have ends := no_crossing (p,q) target
  have p_out : p ∉ A := by
    intro pa
    have qa := ends.1 (Finset.mem_sdiff.mpr ⟨pa,hp⟩)
    exact survives.elim (fun h => h pa) (fun h => h qa)
  have q_out : q ∉ A := by
    intro qa
    exact p_out (ends.2 (Finset.mem_sdiff.mpr ⟨qa,hq⟩))
  have full := contracted (S ∪ A) (Finset.mem_union_left _ hx)
    (by simp [hp,p_out]) (by simp [hq,q_out]) (Or.inr Finset.subset_union_right)
  have le := filling_sealed edges S A no_crossing
  omega

end HajosSearch
