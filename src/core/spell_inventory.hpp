#ifndef SPELL_INVENTORY_HPP
#define SPELL_INVENTORY_HPP

#include "state/save_system.hpp"
#include <cstdint>
#include <vector>

namespace ff1 {
namespace SpellInventory {

// Returns the index of a free (spell_id==0xFF) slot in spell_inventory, or -1 if full.
int find_free_slot(const GameSaveData& save);

// Add a new unassigned copy of spell_id to the party inventory.
// Returns the copy index on success, -1 if the inventory is full.
int add_copy(GameSaveData& save, uint8_t spell_id);

// Assign an existing copy (by index) to hero_idx spell slot [tier][slot].
// Fails (returns false) if:
//   - The hero cannot learn the spell (class gate)
//   - The target slot is already occupied by a different copy
//   - Any index is out of range
// On success, marks copy as equipped and updates hero.spells[tier][slot].
bool assign(GameSaveData& save, int copy_idx, uint8_t hero_idx, uint8_t tier, uint8_t slot);

// Unassign a copy -- clears its equipped_* fields and sets hero.spells[tier][slot] = 0xFF.
// Returns false if copy_idx is invalid or already unassigned.
bool unassign(GameSaveData& save, int copy_idx);

// Move an assigned copy to a new hero/tier/slot (atomic unassign+assign).
// Destination slot must be empty (0xFF).
bool move(GameSaveData& save, int copy_idx, uint8_t target_hero, uint8_t target_tier, uint8_t target_slot);

// Rebuild hero.spells[8][3] from spell_inventory for one hero.
void sync_hero_spells(GameSaveData& save, uint8_t hero_idx);

// Rebuild all four heroes spell arrays.
void sync_all_heroes(GameSaveData& save);

// Count unassigned copies of a specific spell_id.
int count_unassigned(const GameSaveData& save, uint8_t spell_id);

// Count all unassigned copies (any spell).
int count_all_unassigned(const GameSaveData& save);

// Return indices of all unassigned copies (for inn UI).
std::vector<int> get_unassigned_copies(const GameSaveData& save);

// Return indices of all copies (assigned or not) for a specific spell_id.
std::vector<int> get_copies_of(const GameSaveData& save, uint8_t spell_id);

// Populate inventory from hero.spells[8][3] (migration from save v2).
void migrate_from_hero_spells(GameSaveData& save);

} // namespace SpellInventory
} // namespace ff1

#endif // SPELL_INVENTORY_HPP
