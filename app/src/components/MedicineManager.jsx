import { useEffect, useMemo, useState } from 'react';
import {
  tubeLabel, checkCapsuleFit, rankTubes, REFERENCE_CAPSULE, TUBE_CAPACITY, NUM_TUBES,
} from '../utils/device';

const DAYS = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
const COLORS = ['#3b82f6', '#ef4444', '#f59e0b', '#10b981', '#8b5cf6', '#ec4899', '#f97316', '#06b6d4'];

const EMPTY_FORM = {
  name: '',
  dosage: '',
  form: 'capsule', // the dispenser only handles capsules
  capsuleDiameterMm: REFERENCE_CAPSULE.diameter,
  capsuleLengthMm: REFERENCE_CAPSULE.length,
  compartmentNumber: null,
  colorHex: '#3b82f6',
  scheduleDays: [0, 1, 2, 3, 4, 5, 6],
  doseTimes: ['08:00'],
  active: true,
};

const FIT_STYLE = {
  ok: { background: 'var(--green-light)', color: 'var(--green)', icon: '✓' },
  borderline: { background: 'var(--yellow-light)', color: 'var(--yellow)', icon: '!' },
  no: { background: 'var(--red-light)', color: 'var(--red)', icon: '✕' },
  invalid: { background: 'var(--gray-100, #f3f4f6)', color: 'var(--gray-500, #6b7280)', icon: '·' },
};

function Note({ level, children }) {
  const st = FIT_STYLE[level] || FIT_STYLE.invalid;
  return (
    <div style={{ marginTop: 6, padding: '6px 10px', borderRadius: 8, fontSize: 12, background: st.background, color: st.color }}>
      <strong style={{ marginRight: 6 }}>{st.icon}</strong>{children}
    </div>
  );
}

function MedicineForm({ initial, editingId, onSave, onCancel, medicines, compartments }) {
  const [form, setForm] = useState(() => ({
    ...EMPTY_FORM,
    ...(initial || {}),
    form: 'capsule',
    capsuleDiameterMm: initial?.capsuleDiameterMm ?? REFERENCE_CAPSULE.diameter,
    capsuleLengthMm: initial?.capsuleLengthMm ?? REFERENCE_CAPSULE.length,
  }));
  const [tubeTouched, setTubeTouched] = useState(Boolean(initial));
  const [newTime, setNewTime] = useState('');
  const [saving, setSaving] = useState(false);
  const [saveError, setSaveError] = useState(null);

  const fit = checkCapsuleFit(form.capsuleDiameterMm, form.capsuleLengthMm);
  const { tubes, best } = useMemo(
    () => rankTubes({ medicines, compartments, editingId }),
    [medicines, compartments, editingId],
  );
  const chosen = tubes.find((t) => t.n === form.compartmentNumber) || null;

  // Follow the recommendation until the user picks a tube themselves.
  useEffect(() => {
    if (!tubeTouched && best && form.compartmentNumber !== best.n) {
      setForm((f) => ({ ...f, compartmentNumber: best.n }));
    }
  }, [best, tubeTouched, form.compartmentNumber]);

  const blockReason =
    fit.level === 'no' || fit.level === 'invalid' ? 'The capsule size doesn\'t fit the dispenser.'
      : !best && !chosen?.available ? `All ${NUM_TUBES} tubes are in use. Delete a medicine to free one.`
        : !chosen ? 'Choose a tube.'
          : !chosen.available ? `${tubeLabel(chosen.n)} is already in use.`
            : null;

  const toggleDay = (idx) => {
    setForm((f) => ({
      ...f,
      scheduleDays: f.scheduleDays.includes(idx)
        ? f.scheduleDays.filter((d) => d !== idx)
        : [...f.scheduleDays, idx].sort(),
    }));
  };

  const addTime = () => {
    if (!newTime || form.doseTimes.includes(newTime)) return;
    setForm((f) => ({ ...f, doseTimes: [...f.doseTimes, newTime].sort() }));
    setNewTime('');
  };

  const removeTime = (t) => {
    setForm((f) => ({ ...f, doseTimes: f.doseTimes.filter((x) => x !== t) }));
  };

  const handleSubmit = async (e) => {
    e.preventDefault();
    if (!form.name || form.doseTimes.length === 0 || form.scheduleDays.length === 0 || blockReason) return;
    setSaving(true);
    setSaveError(null);
    try {
      await onSave({
        ...form,
        form: 'capsule',
        capsuleDiameterMm: Number(form.capsuleDiameterMm),
        capsuleLengthMm: Number(form.capsuleLengthMm),
      });
    } catch (err) {
      setSaveError(err?.message || 'Failed to save. Check your connection and try again.');
    } finally {
      setSaving(false);
    }
  };

  return (
    <form onSubmit={handleSubmit}>
      <div className="grid-2">
        <div className="form-group">
          <label className="form-label">Medicine Name *</label>
          <input
            className="form-input"
            value={form.name}
            onChange={(e) => setForm((f) => ({ ...f, name: e.target.value }))}
            placeholder="e.g. Metformin"
            required
          />
        </div>
        <div className="form-group">
          <label className="form-label">Dosage Strength *</label>
          <input
            className="form-input"
            value={form.dosage}
            onChange={(e) => setForm((f) => ({ ...f, dosage: e.target.value }))}
            placeholder="e.g. 500mg"
            required
          />
        </div>
      </div>

      <div className="form-group">
        <label className="form-label">Capsule Size (mm)</label>
        <div style={{ display: 'flex', gap: 8, alignItems: 'center' }}>
          <input
            type="number" step="0.1" min="0" className="form-input" style={{ flex: 1 }}
            aria-label="Capsule diameter in mm"
            value={form.capsuleDiameterMm}
            onChange={(e) => setForm((f) => ({ ...f, capsuleDiameterMm: e.target.value }))}
          />
          <span style={{ color: 'var(--gray-400, #9ca3af)' }}>Ø ×</span>
          <input
            type="number" step="0.1" min="0" className="form-input" style={{ flex: 1 }}
            aria-label="Capsule length in mm"
            value={form.capsuleLengthMm}
            onChange={(e) => setForm((f) => ({ ...f, capsuleLengthMm: e.target.value }))}
          />
          <span style={{ color: 'var(--gray-400, #9ca3af)' }}>long</span>
        </div>
        <Note level={fit.level}>{fit.message}</Note>
      </div>

      <div className="form-group">
        <label className="form-label">Tube</label>
        <select
          className="form-select"
          value={form.compartmentNumber ?? ''}
          onChange={(e) => { setTubeTouched(true); setForm((f) => ({ ...f, compartmentNumber: Number(e.target.value) })); }}
        >
          {form.compartmentNumber == null && <option value="" disabled>No free tube</option>}
          {tubes.map((t) => (
            <option key={t.n} value={t.n} disabled={!t.available}>
              {tubeLabel(t.n)}{best && t.n === best.n ? ' (recommended)' : ''}: {t.reason}
            </option>
          ))}
        </select>
        {chosen && (
          <Note level={!chosen.available ? 'no' : chosen.score === 1 ? 'borderline' : 'ok'}>
            {best && chosen.n === best.n ? 'Recommended. ' : ''}{tubeLabel(chosen.n)}: {chosen.reason}.
            {chosen.available && !editingId && ` After saving, fill it with up to ${TUBE_CAPACITY} capsules and press Refilled in Hardware Monitor.`}
          </Note>
        )}
        {best && chosen && chosen.available && chosen.n !== best.n && (
          <button
            type="button" className="btn btn-secondary btn-sm" style={{ marginTop: 6 }}
            onClick={() => setForm((f) => ({ ...f, compartmentNumber: best.n }))}
          >
            Use recommended: {tubeLabel(best.n)}
          </button>
        )}
      </div>

      <div className="form-group">
        <label className="form-label">Color Marker</label>
        <div style={{ display: 'flex', gap: 8, marginTop: 4 }}>
          {COLORS.map((c) => (
            <div
              key={c}
              onClick={() => setForm((f) => ({ ...f, colorHex: c }))}
              style={{
                width: 26, height: 26, borderRadius: '50%', background: c, cursor: 'pointer',
                border: form.colorHex === c ? '3px solid #111' : '3px solid transparent',
                transition: 'border 0.1s',
              }}
            />
          ))}
        </div>
      </div>

      <div className="form-group">
        <label className="form-label">Schedule Days</label>
        <div className="day-chips">
          {DAYS.map((d, idx) => (
            <div
              key={d}
              className={`day-chip ${form.scheduleDays.includes(idx) ? 'selected' : ''}`}
              onClick={() => toggleDay(idx)}
            >
              {d}
            </div>
          ))}
        </div>
      </div>

      <div className="form-group">
        <label className="form-label">Dose Times</label>
        <div className="time-tags">
          {form.doseTimes.map((t) => (
            <span key={t} className="time-tag">
              {t}
              <button type="button" onClick={() => removeTime(t)}>×</button>
            </span>
          ))}
        </div>
        <div style={{ display: 'flex', gap: 8, marginTop: 8 }}>
          <input
            type="time"
            className="form-input"
            style={{ flex: 1 }}
            value={newTime}
            onChange={(e) => setNewTime(e.target.value)}
          />
          <button type="button" className="btn btn-secondary" onClick={addTime}>
            + Add Time
          </button>
        </div>
      </div>

      {blockReason && (
        <div className="error-state" role="alert" style={{ marginBottom: 12 }}>{blockReason}</div>
      )}

      {saveError && (
        <div className="error-state" role="alert" style={{ marginBottom: 12 }}>
          Couldn't save: {saveError}
        </div>
      )}

      <div style={{ display: 'flex', gap: 10, marginTop: 6 }}>
        <button type="submit" className="btn btn-primary" disabled={saving || Boolean(blockReason)}>
          {saving ? 'Saving…' : '💾 Save Medicine'}
        </button>
        <button type="button" className="btn btn-secondary" onClick={onCancel}>
          Cancel
        </button>
      </div>
    </form>
  );
}

export default function MedicineManager({ medicines, compartments = {}, addMedicine, updateMedicine, deleteMedicine }) {
  const [showForm, setShowForm] = useState(false);
  const [editId, setEditId] = useState(null);
  const [deleteConfirm, setDeleteConfirm] = useState(null);

  const medCount = Object.keys(medicines).length;

  const handleSave = async (form) => {
    if (editId) {
      await updateMedicine(editId, form);
    } else {
      await addMedicine(form);
    }
    setShowForm(false);
    setEditId(null);
  };

  const handleEdit = (med) => {
    setEditId(med.id);
    setShowForm(true);
  };

  const handleDelete = async (id) => {
    await deleteMedicine(id);
    setDeleteConfirm(null);
  };

  const medList = Object.values(medicines);

  return (
    <div>
      <div className="page-header" style={{ display: 'flex', alignItems: 'flex-start', justifyContent: 'space-between' }}>
        <div>
          <h2>Medicine Manager</h2>
          <p>Up to {NUM_TUBES} capsule medicines, one per tube. Each dose drops one capsule. The app recommends a tube for each new medicine.</p>
        </div>
        <button
          className="btn btn-primary"
          onClick={() => { setShowForm(true); setEditId(null); }}
          disabled={medCount >= NUM_TUBES}
          title={medCount >= NUM_TUBES ? `All ${NUM_TUBES} tubes are in use` : undefined}
        >
          + Add Medicine
        </button>
      </div>

      {showForm && (
        <div className="card" style={{ marginBottom: 20 }}>
          <div className="card-title">
            {editId ? '✏️ Edit Medicine' : '➕ Add New Medicine'}
          </div>
          <MedicineForm
            key={editId || 'new'}
            initial={editId ? medicines[editId] : null}
            editingId={editId}
            medicines={medicines}
            compartments={compartments}
            onSave={handleSave}
            onCancel={() => { setShowForm(false); setEditId(null); }}
          />
        </div>
      )}

      <div className="card">
        <div className="card-title">💊 Current Medicines ({medList.length} of {NUM_TUBES} tubes)</div>
        {medList.length === 0 ? (
          <div className="empty-state">
            No medicines added yet. Click "Add Medicine" to get started.
          </div>
        ) : (
          <div className="med-list">
            {medList.map((med) => (
              <div className="med-item" key={med.id}>
                <div className="med-color-dot" style={{ background: med.colorHex }} />
                <div className="med-info">
                  <div className="med-name">{med.name}</div>
                  <div className="med-detail">
                    {med.dosage} · capsule{med.capsuleDiameterMm ? ` ${med.capsuleDiameterMm}×${med.capsuleLengthMm} mm` : ''} · {tubeLabel(med.compartmentNumber)}
                    {' · '}
                    {med.doseTimes.join(', ')}
                    {' · '}
                    {med.scheduleDays.map((d) => DAYS[d]).join(', ')}
                  </div>
                </div>
                <div className="med-actions">
                  <button
                    className="btn btn-secondary btn-sm"
                    onClick={() => handleEdit(med)}
                  >
                    ✏️ Edit
                  </button>
                  {deleteConfirm === med.id ? (
                    <>
                      <button className="btn btn-danger btn-sm" onClick={() => handleDelete(med.id)}>
                        Confirm Delete
                      </button>
                      <button className="btn btn-secondary btn-sm" onClick={() => setDeleteConfirm(null)}>
                        Cancel
                      </button>
                    </>
                  ) : (
                    <button
                      className="btn btn-danger btn-sm"
                      onClick={() => setDeleteConfirm(med.id)}
                    >
                      🗑️
                    </button>
                  )}
                </div>
              </div>
            ))}
          </div>
        )}
      </div>
    </div>
  );
}
