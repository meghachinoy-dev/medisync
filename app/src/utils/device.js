// Physical facts about the dispenser (capsule dispensing assembly ED-CDA-01).
// Keep these in step with firmware/medisync_firmware/config.h.

export const NUM_TUBES = 6;

// 135 mm tube / 20.9 mm capsule = 6 in the tube + 1 in the disc pocket.
export const TUBE_CAPACITY = 7;

// Matches LOW_STOCK_THRESHOLD in config.h.
export const LOW_STOCK_THRESHOLD = 2;

// The capsule the unit was designed around (technical description, section 3).
export const REFERENCE_CAPSULE = { diameter: 7.5, length: 20.9 };
export const CAPSULE_SIZE = `${REFERENCE_CAPSULE.diameter} mm × ${REFERENCE_CAPSULE.length} mm`;

// All six tubes are identical, and a tube is not tied to a day: any tube can
// hold any one medicine, so the unit takes up to 6 different medicines.
export const tubeLabel = (n) => `Tube ${n}`;

// ── Capsule fit ──────────────────────────────────────────────────────────────
// Limits come from the CAD: 10 mm tube bore, Ø9 mm disc pocket, 21 mm thick
// disc with ~0.5 mm gap under the tube. They are design estimates; anything
// marked "borderline" should be tried with dummy capsules first.
const FIT = {
  maxDiameter: 8.5,      // Ø9 pocket minus clearance
  minDiameter: 4.6,      // two thinner capsules could enter the pocket side by side
  okLength: [20.0, 21.0],
  hardLength: [19.5, 21.4],
};

export function checkCapsuleFit(diameter, length) {
  const d = Number(diameter);
  const l = Number(length);
  if (!(d > 0) || !(l > 0)) {
    return { level: 'invalid', message: 'Enter the capsule diameter and length in mm.' };
  }
  if (d > FIT.maxDiameter) {
    return { level: 'no', message: `Too wide: ${d} mm won't drop into the Ø9 mm disc pocket (max ${FIT.maxDiameter} mm).` };
  }
  if (d < FIT.minDiameter) {
    return { level: 'no', message: `Too thin: below ${FIT.minDiameter} mm two capsules can enter the pocket at once.` };
  }
  if (l > FIT.hardLength[1]) {
    return { level: 'no', message: `Too long: ${l} mm sticks out of the 21 mm disc and would jam against the tube.` };
  }
  if (l < FIT.hardLength[0]) {
    return { level: 'no', message: `Too short: under ${FIT.hardLength[0]} mm the next capsule pokes into the pocket and can be pinched or drop too.` };
  }
  if (l < FIT.okLength[0] || l > FIT.okLength[1]) {
    return { level: 'borderline', message: `Borderline fit: the disc is made for ${REFERENCE_CAPSULE.length} mm capsules. Test with dummy capsules first.` };
  }
  return { level: 'ok', message: `Fits the tubes and disc pockets (made for ${CAPSULE_SIZE}).` };
}

// ── Tube recommendation ─────────────────────────────────────────────────────
// Ranks the six tubes for a medicine:
//   taken by another medicine  → not available
//   already holds this medicine → best when editing
//   free and empty              → ready to fill
//   free, count not reported    → probably fine
//   free but has capsules left  → leftovers of an earlier medicine; empty it first
export function rankTubes({ medicines = {}, compartments = {}, editingId = null }) {
  const owners = {};
  Object.values(medicines).forEach((m) => {
    if (m && m.id !== editingId) owners[m.compartmentNumber] = m;
  });

  const tubes = [];
  for (let n = 1; n <= NUM_TUBES; n += 1) {
    const c = compartments[n] || compartments[String(n)] || {};
    const left = typeof c.pillsRemaining === 'number' ? c.pillsRemaining : null;
    const owner = owners[n];
    let score;
    let reason;
    if (owner) {
      score = -1;
      reason = `In use by ${owner.name}`;
    } else if (editingId && c.medicineId === editingId) {
      score = 4;
      reason = left === null ? 'Already holds this medicine' : `Already holds this medicine (${left} of ${TUBE_CAPACITY} left)`;
    } else if (left === 0) {
      score = 3;
      reason = 'Free and empty, ready to fill';
    } else if (left === null) {
      score = 2;
      reason = 'Free (capsule count not reported yet)';
    } else {
      score = 1;
      const from = c.medicineName ? ` of ${c.medicineName}` : '';
      reason = `Free, but still holds ${left} capsule${left === 1 ? '' : 's'}${from}. Empty it before filling`;
    }
    tubes.push({ n, available: score >= 0, score, reason, left });
  }

  const best = tubes
    .filter((t) => t.available)
    .sort((a, b) => b.score - a.score || a.n - b.n)[0] || null;
  return { tubes, best };
}
