import Mathlib.Data.List.Basic
import Lean.Elab.Tactic.Omega

/-!
# Replacing two outside ends by one degree-two vertex

The smaller graph consists of the internal edges, two stubs meeting at a
degree-two junction, and a third stub ending in a leaf. In the larger graph
the two paired stubs and a path in the connected complement provide a single
chain between their inside ends. The third stub and any other edges go in
the remaining edge list. The theorem compares actual cut sizes. In particular
it applies when the target of a fan is one of the paired stubs.
-/

namespace HajosSearch.TwoPorts
variable {V : Type*}

def dist (a b : Bool) : ℕ := if a = b then 0 else 1

def cost (side : V → Bool) : List (V × V) → ℕ
  | [] => 0
  | (u,v) :: es => dist (side u) (side v) + cost side es

theorem cost_append (s : V → Bool) (es fs : List (V × V)) :
    cost s (es ++ fs) = cost s es + cost s fs := by
  induction es with
  | nil => simp [cost]
  | cons e es ih =>
    obtain ⟨u,v⟩ := e
    simp [cost, ih, Nat.add_assoc]

def chain (u : V) : List V → V → List (V × V)
  | [], v => [(u,v)]
  | w :: ws, v => (u,w) :: chain w ws v

private theorem dist_triangle (a b c : Bool) : dist a c ≤ dist a b + dist b c := by
  cases a <;> cases b <;> cases c <;> decide

theorem chain_cost (side : V → Bool) (u v : V) (mid : List V) :
    dist (side u) (side v) ≤ cost side (chain u mid v) := by
  induction mid generalizing u with
  | nil => simp [chain, cost]
  | cons w ws ih =>
    simp only [chain, cost]
    have via := dist_triangle (side u) (side w) (side v)
    have rest := ih w
    omega

inductive Target (V : Type*)
  | internal (p q : V) | first | second | third

/-- Which ends of the target must be outside on the piece itself. -/
def missesInside (s : V → Bool) (u v t : V) : Target V → Prop
  | .internal p q => s p = false ∧ s q = false
  | .first => s u = false
  | .second => s v = false
  | .third => s t = false

/-- Both target ends must be outside in the auxiliary graph. -/
def missesAux (s : V → Bool) (u v t : V) (junction leaf : Bool) : Target V → Prop
  | .internal p q => s p = false ∧ s q = false
  | .first => s u = false ∧ junction = false
  | .second => s v = false ∧ junction = false
  | .third => s t = false ∧ leaf = false

private theorem choose_sides (s : V → Bool) (u v t : V) (f : Target V)
    (h : missesInside s u v t f) :
    missesAux s u v t (s u && s v) (s t) f := by
  cases f <;> simp_all [missesInside, missesAux]

private theorem junction_cost (a b : Bool) :
    dist a (a && b) + dist b (a && b) = dist a b := by
  cases a <;> cases b <;> decide

/-- Transfer the lower bound on every separating cut in the auxiliary graph
to an arbitrary separating cut of the original graph. Its two paired stubs
and their exterior connector appear in the chain; each edge copy is used once. -/
theorem lift (inside other : List (V × V)) (x u v t : V) (f : Target V) (k : ℕ)
    (fan : ∀ (s : V → Bool) (w leaf : Bool), s x = true →
      missesAux s u v t w leaf f →
      k ≤ cost s inside + (dist (s u) w + dist (s v) w) + dist (s t) leaf)
    (side : V → Bool) (hx : side x = true) (ht : missesInside side u v t f)
    (mid : List V) :
    k ≤ cost side (inside ++ chain u mid v ++ other) := by
  have lower := fan side (side u && side v) (side t) hx (choose_sides side u v t f ht)
  rw [junction_cost] at lower
  have last : dist (side t) (side t) = 0 := by simp [dist]
  rw [last, Nat.add_zero] at lower
  simp only [cost_append]
  have via := chain_cost side u v mid
  omega

end HajosSearch.TwoPorts
