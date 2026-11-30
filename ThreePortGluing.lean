import Mathlib.Data.Fintype.Basic
import Mathlib.Tactic.Tauto

/-!
# Gluing two three-edge boundaries through a vertex of degree two

Proper colorings of either piece can have their color names permuted.
A pattern records precisely which of its three boundary colors are equal.
The first two colors must match across the pieces. The third colors must
differ, because those two edges meet at the vertex of degree two.
-/

namespace HajosSearch.ThreePorts

inductive Pattern
  | allEqual | eq01 | eq02 | eq12 | allDifferent
  deriving DecidableEq

def pattern (a b c : Fin 4) : Pattern :=
  if a = b then (if b = c then .allEqual else .eq01)
  else if a = c then .eq02
  else if b = c then .eq12 else .allDifferent

/-- For each of the three pairs of positions some attainable pattern distinguishes them. -/
def separates (P : Pattern → Prop) : Prop :=
  (P .allDifferent ∨ P .eq02 ∨ P .eq12) ∧
  (P .allDifferent ∨ P .eq01 ∨ P .eq12) ∧
  (P .allDifferent ∨ P .eq01 ∨ P .eq02)

inductive Core
  | distinct | firstSecond | firstThird | secondThird

def accepts : Core → Pattern → Bool
  | .distinct, .allDifferent => true
  | .firstSecond, .eq01 | .firstSecond, .eq02 => true
  | .firstThird, .eq01 | .firstThird, .eq12 => true
  | .secondThird, .eq02 | .secondThird, .eq12 => true
  | _, _ => false

private theorem hasCore (P : Pattern → Prop) (h : separates P) :
    ∃ i : Core, ∀ p, accepts i p = true → P p := by
  have options : P .allDifferent ∨ (P .eq01 ∧ P .eq02) ∨
      (P .eq01 ∧ P .eq12) ∨ (P .eq02 ∧ P .eq12) := by
    unfold separates at h
    tauto
  rcases options with h | ⟨h₁,h₂⟩ | ⟨h₁,h₃⟩ | ⟨h₂,h₃⟩
  · exact ⟨.distinct, by intro p; cases p <;> simp_all [accepts]⟩
  · exact ⟨.firstSecond, by intro p; cases p <;> simp_all [accepts]⟩
  · exact ⟨.firstThird, by intro p; cases p <;> simp_all [accepts]⟩
  · exact ⟨.secondThird, by intro p; cases p <;> simp_all [accepts]⟩

private theorem coreColors (i j : Core) :
    ∃ a b c d : Fin 4, c ≠ d ∧
      accepts i (pattern a b c) = true ∧ accepts j (pattern a b d) = true := by
  cases i <;> cases j <;> decide

theorem compatible (P Q : Pattern → Prop) (hp : separates P) (hq : separates Q) :
    ∃ a b c d : Fin 4, c ≠ d ∧ P (pattern a b c) ∧ Q (pattern a b d) := by
  obtain ⟨i, hi⟩ := hasCore P hp
  obtain ⟨j, hj⟩ := hasCore Q hq
  obtain ⟨a,b,c,d,hcd,hL,hR⟩ := coreColors i j
  exact ⟨a,b,c,d,hcd,hi _ hL,hj _ hR⟩

end HajosSearch.ThreePorts
