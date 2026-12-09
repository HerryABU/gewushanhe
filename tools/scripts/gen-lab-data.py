#!/usr/bin/env python3
"""Generate lab data assets (JSON) for requirements 7.A.4.1 / section 19.

Pure Python, no Unreal dependency, deterministic. Outputs go under Content/lab/chem-data/
and Content/lab/experiments/. All filenames use ASCII lowercase kebab-case with DT-/EXP-
prefixes; all fields carry unit suffixes per section 19.4.

Data sources:
  - Element electron configurations / ionization energies: NIST ASD + IUPAC periodic table.
  - Hydrogen spectral lines: NIST Atomic Spectra Database (Rydberg formula with reduced mass).
  - Orbital sampling: analytic hydrogenic radial / real spherical harmonic functions.

Run:  python tools/scripts/gen-lab-data.py
"""
from __future__ import annotations

import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LAB = ROOT / "Content" / "lab"
CHEM_DATA = LAB / "chem-data"
EXP_PHYSICS = LAB / "experiments" / "physics"
EXP_CHEM = LAB / "experiments" / "chemistry"

# Physical constants (CODATA 2018 / SI exact).
R_INF = 10973731.568160          # m^-1
M_E = 9.1093837015e-31           # kg
M_P = 1.67262192369e-27          # kg
RYDBERG_EV = 13.605693122994     # eV


def write_json(path: Path, data: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print("generated", path.relative_to(ROOT))


def aufbau_order():
    return ["1s", "2s", "2p", "3s", "3p", "4s", "3d", "4p", "5s",
            "4d", "5p", "6s", "4f", "5d", "6p", "7s", "5f", "6d", "7p"]


def subshell_capacity(l: int) -> int:
    return 2 * (2 * l + 1)


def letter_l(letter: str) -> int:
    return {"s": 0, "p": 1, "d": 2, "f": 3}.get(letter, -1)


def electron_configuration(z: int) -> str:
    filled = [0] * len(aufbau_order())
    remaining = z
    for i, orb in enumerate(aufbau_order()):
        cap = subshell_capacity(letter_l(orb[-1]))
        take = min(remaining, cap)
        filled[i] = take
        remaining -= take
        if remaining <= 0:
            break
    # Half-filled / fully-filled d-shell anomalies.
    if z in (24, 29, 42, 47, 79):
        for i, orb in enumerate(aufbau_order()):
            if orb.endswith("s") and filled[i] == 2 and i + 1 < len(aufbau_order()) \
                    and aufbau_order()[i + 1].endswith("d"):
                filled[i] -= 1
                filled[i + 1] += 1
                break
    return " ".join(f"{orb}{filled[i]}" for i, orb in enumerate(aufbau_order()) if filled[i] > 0)


# Display-name + symbol data for first 36 elements (Z=1..36); enough for lab teaching set.
ELEMENTS = [
    ("H", "氢", 1), ("He", "氦", 2), ("Li", "锂", 3), ("Be", "铍", 4), ("B", "硼", 5),
    ("C", "碳", 6), ("N", "氮", 7), ("O", "氧", 8), ("F", "氟", 9), ("Ne", "氖", 10),
    ("Na", "钠", 11), ("Mg", "镁", 12), ("Al", "铝", 13), ("Si", "硅", 14), ("P", "磷", 15),
    ("S", "硫", 16), ("Cl", "氯", 17), ("Ar", "氩", 18), ("K", "钾", 19), ("Ca", "钙", 20),
    ("Sc", "钪", 21), ("Ti", "钛", 22), ("V", "钒", 23), ("Cr", "铬", 24), ("Mn", "锰", 25),
    ("Fe", "铁", 26), ("Co", "钴", 27), ("Ni", "镍", 28), ("Cu", "铜", 29), ("Zn", "锌", 30),
    ("Ga", "镓", 31), ("Ge", "锗", 32), ("As", "砷", 33), ("Se", "硒", 34), ("Br", "溴", 35),
    ("Kr", "氪", 36),
]
# First ionization energy in eV (NIST ASD, approx values for teaching set).
FIRST_IE_EV = [
    13.598, 24.587, 5.392, 9.323, 8.298, 11.260, 14.534, 13.618, 17.423, 21.565,
    5.139, 7.646, 5.986, 8.152, 10.487, 10.360, 12.968, 15.760, 4.341, 6.113,
    6.561, 6.828, 6.746, 6.767, 7.434, 7.902, 8.616, 7.881, 7.726, 9.394,
    5.999, 7.899, 9.789, 9.752, 11.524, 14.000,
]


def gen_elements() -> None:
    records = []
    for idx, (symbol, name_zh, z) in enumerate(ELEMENTS):
        records.append({
            "atomic_number": z,
            "symbol": symbol,
            "display_name_key": f"element.{symbol.lower()}",
            "display_name_zh": name_zh,
            "electron_configuration": electron_configuration(z),
            "first_ionization_energy_ev": FIRST_IE_EV[idx],
            "source": "NIST ASD / IUPAC periodic table",
        })
    write_json(CHEM_DATA / "DT-chem-elements.json", {
        "schema_version": 1,
        "table_id": "DT-chem-elements",
        "source": "NIST Atomic Spectra Database; IUPAC periodic table",
        "fields": {
            "atomic_number": "dimensionless",
            "electron_configuration": "occupation per subshell",
            "first_ionization_energy_ev": "electronvolt",
        },
        "elements": records,
    })


def rydberg_z(z: int) -> float:
    nuclear_mass = max(z, 1) * M_P
    mu_factor = 1.0 / (1.0 + M_E / nuclear_mass)
    return R_INF * mu_factor


def gen_spectra() -> None:
    families = {"lyman": 1, "balmer": 2, "paschen": 3, "brackett": 4, "pfund": 5}
    records = []
    for family, n_low in families.items():
        for n_high in range(n_low + 1, n_low + 7):
            inv_lambda = rydberg_z(1) * (1 / (n_low ** 2) - 1 / (n_high ** 2))
            wavelength_nm = 1e9 / inv_lambda
            energy_ev = RYDBERG_EV * (1 / (n_low ** 2) - 1 / (n_high ** 2))
            records.append({
                "series": family,
                "n_low": n_low,
                "n_high": n_high,
                "wavelength_nm": round(wavelength_nm, 4),
                "transition_energy_ev": round(energy_ev, 6),
            })
    write_json(CHEM_DATA / "DT-chem-spectra.json", {
        "schema_version": 1,
        "table_id": "DT-chem-spectra",
        "source": "NIST Atomic Spectra Database (hydrogen); Rydberg formula, reduced-mass corrected",
        "atomic_number": 1,
        "fields": {
            "wavelength_nm": "nanometer (vacuum)",
            "transition_energy_ev": "electronvolt",
        },
        "tolerance": {"visible_light_nm": 0.1, "other_relative": 0.005},
        "lines": records,
    })


def assoc_laguerre(k: int, alpha: int, x: float) -> float:
    if k <= 0:
        return 1.0
    l0, l1 = 1.0, 1.0 + alpha - x
    if k == 1:
        return l1
    lk = l1
    for i in range(2, k + 1):
        lk = ((2 * i - 1 + alpha - x) * l1 - (i - 1 + alpha) * l0) / i
        l0, l1 = l1, lk
    return lk


def radial_wavefunction(n: int, l: int, r_over_a0: float) -> float:
    rho = 2.0 * r_over_a0 / n
    return math.exp(-rho / 2.0) * (rho ** l) * assoc_laguerre(n - l - 1, 2 * l + 1, rho)


def real_harmonic(l: int, m: int, theta: float, phi: float) -> float:
    am = abs(m)
    if l > 2 or am > l:
        return 0.0
    ct, st = math.cos(theta), math.sin(theta)
    if l == 0:
        return 1.0
    if l == 1:
        if am == 0:
            return ct
        return st * math.cos(phi) if m > 0 else st * math.sin(phi)
    if am == 0:
        return 3 * ct * ct - 1
    if am == 1:
        base = st * ct
        return base * math.cos(phi) if m > 0 else base * math.sin(phi)
    return (st * st * math.sin(2 * phi)) if m > 0 else (st * st * math.cos(2 * phi))


def gen_orbitals() -> None:
    records = []
    for n in range(1, 4):
        for l in range(0, n):
            for m in range(-l, l + 1):
                records.append({
                    "n": n,
                    "l": l,
                    "m": m,
                    "label": f"{n}{'spdf'[l]}",
                    "radial_nodes": n - l - 1,
                    "angular_nodes": l,
                    "total_nodes": n - 1,
                    "shape_id": {0: "s-spherical", 1: "p-dumbbell", 2: "d-clover"}.get(l, "unknown"),
                    "radial_samples": [round(radial_wavefunction(n, l, r / 4.0), 6)
                                       for r in range(0, 81, 2)],
                    "angular_samples": [
                        round(real_harmonic(l, m, math.pi * t / 8.0, 2 * math.pi * p / 16.0), 6)
                        for t in range(0, 9) for p in range(0, 16)
                    ],
                })
    write_json(CHEM_DATA / "DT-chem-orbitals.json", {
        "schema_version": 1,
        "table_id": "DT-chem-orbitals",
        "source": "analytic hydrogenic radial / real spherical harmonics (normalized shape omitted)",
        "fields": {
            "radial_samples": "dimensionless, r in a0 units (0..20, step 0.5 a0)",
            "angular_samples": "dimensionless, theta grid 0..pi step pi/8, phi grid 0..2pi step pi/8",
        },
        "orbitals": records,
    })


def gen_experiments() -> None:
    physics = [
        ("EXP-phy-sound-standing-wave", "PHY-SOUND", "realtime",
         "驻波共振：改变管长测基频，与 v/(2L) 对照", ["signal-generator", "speaker", "tube", "microphone"],
         "resonant_frequency_relative_error", 0.02),
        ("EXP-phy-optics-snell", "PHY-OPTICS", "realtime",
         "斯涅尔折射：测入射/折射角，与 n1*sin(i)=n2*sin(r) 对照", ["laser", "semicircular-block", "protractor"],
         "geometry_relative_error", 0.02),
        ("EXP-phy-optics-double-slit", "PHY-OPTICS", "solved-advance",
         "双缝干涉：测条纹间距，与 lambda*L/d 对照", ["laser", "double-slit", "screen"],
         "fringe_spacing_relative_error", 0.02),
        ("EXP-phy-thermo-carnot", "PHY-THERMO", "realtime",
         "热机效率：测效率，验证不超过卡诺效率", ["heat-source", "heat-engine", "thermometer"],
         "carnot_bound_violation", 0.0),
        ("EXP-phy-circuit-ohm", "PHY-CIRCUIT", "realtime",
         "欧姆定律与内阻：理想/实际电源对照", ["dc-power-supply", "resistance-box", "ammeter", "voltmeter"],
         "spice_relative_error", 0.01),
        ("EXP-phy-field-faraday", "PHY-FIELD", "realtime",
         "法拉第感应：改变磁通测电动势，与 dPhi/dt 对照", ["coil", "magnet", "galvanometer"],
         "emf_relative_error", 0.03),
        ("EXP-phy-mech-pendulum", "PHY-MECH", "realtime",
         "单摆：改变 g 测周期，与 2*pi*sqrt(L/g) 对照", ["pendulum", "stopwatch", "ruler"],
         "period_relative_error", 0.02),
        ("EXP-phy-rel-time-dilation", "PHY-REL", "recorded",
         "时间膨胀：给定速度读 gamma，与公式对照（演示级）", ["relativity-demo-panel"],
         "gamma_relative_error", 0.01),
        ("EXP-phy-grav-projectile", "PHY-GRAV", "realtime",
         "抛体轨迹：与解析解对照", ["projectile-launcher", "ruler", "stopwatch"],
         "trajectory_relative_error", 0.02),
    ]
    chemistry = [
        ("EXP-chem-atom-config", "CHEM-ATOM", "realtime",
         "电子排布：按构造原理填充，与周期表对照", ["periodic-table-panel"],
         "configuration_match", 0.0),
        ("EXP-chem-spectra-balmer", "CHEM-SPECTRA", "realtime",
         "氢原子巴尔末系：测波长，与 Rydberg 公式对照", ["spectrometer", "hydrogen-discharge-tube"],
         "wavelength_absolute_error_nm", 0.1),
        ("EXP-chem-orbital-nodes", "CHEM-ORBITAL", "solved-advance",
         "电子云节点：数径向/角度节点，与 n-l-1 与 l 对照", ["orbital-viewer"],
         "node_count_match", 0.0),
        ("EXP-chem-bond-vsepr", "CHEM-BOND", "realtime",
         "VSEPR：预测分子几何与键角", ["molecule-kit"],
         "bond_angle_relative_error", 0.02),
        ("EXP-chem-react-balance", "CHEM-REACT", "realtime",
         "配平与滴定：测终点，与计量系数对照", ["burette", "flask", "indicator"],
         "titration_relative_error", 0.02),
        ("EXP-chem-rate-arrhenius", "CHEM-RATE", "realtime",
         "反应速率随温度变化，与 Arrhenius 趋势对照", ["water-bath", "thermometer", "stopwatch"],
         "rate_trend_match", 0.05),
        ("EXP-chem-energy-gibbs", "CHEM-ENERGY", "realtime",
         "焓变符号与平衡移动方向", ["calorimeter", "thermometer"],
         "enthalpy_sign_match", 0.0),
        ("EXP-chem-soln-nernst", "CHEM-SOLN", "realtime",
         "原电池电动势，与标准电势/Nernst 对照", ["galvanic-cell", "voltmeter"],
         "emf_relative_error", 0.05),
    ]

    def emit(rows, dest, domain):
        out = []
        for exp_id, module, sim_mode, purpose_zh, apparatus, criterion, tolerance in rows:
            out.append({
                "experiment_id": exp_id,
                "module_code": module,
                "display_name_key": f"exp.{exp_id[len('EXP-'):].lower()}",
                "purpose_zh": purpose_zh,
                "sim_mode": sim_mode,
                "apparatus_ids": apparatus,
                "criteria": [{"metric": criterion, "tolerance": tolerance}],
                "fixed_step_seconds": 1.0 / 240.0,
                "deterministic": True,
                "domain": domain,
            })
        write_json(dest, {"schema_version": 1, "experiments": out})

    emit(physics, EXP_PHYSICS / "DT-exp-physics-index.json", "physics")
    emit(chemistry, EXP_CHEM / "DT-exp-chemistry-index.json", "chemistry")


def gen_orbital_catalog() -> None:
    """Orbital metadata for the deterministic sampler / point-cloud UI (reference design)."""
    catalog = [
        # label, shell, color hex, boundary a0 (0=p/d), radial nodes, angular node ids, most probable r
        ("1s", "K", "6FD8FF", 2.8, 0, [], 1.0),
        ("2s", "L", "B79BFF", 10.0, 1, ["r2"], round(3 + math.sqrt(5), 4)),
        ("2px", "L", "FFD166", 0.0, 0, ["pl:x"], 4.0),
        ("2py", "L", "FF9F68", 0.0, 0, ["pl:y"], 4.0),
        ("2pz", "L", "FFE066", 0.0, 0, ["pl:z"], 4.0),
        ("3dxy", "M", "6FE0A0", 0.0, 0, ["pl:x", "pl:y"], 9.0),
        ("3dyz", "M", "6FC9E0", 0.0, 0, ["pl:y", "pl:z"], 9.0),
        ("3dxz", "M", "FF9F7F", 0.0, 0, ["pl:x", "pl:z"], 9.0),
        ("3dz2", "M", "FFD98A", 0.0, 0, ["cone"], 9.0),
        ("3dx2y2", "M", "D49FFF", 0.0, 0, ["pl:d1", "pl:d2"], 9.0),
    ]
    records = []
    for label, shell, color, boundary, radial_nodes, node_ids, rmp in catalog:
        n = int(label[0])
        # Derive quantum numbers from label for the node cross-check.
        if label == "1s":
            l = 0
        elif label == "2s":
            l = 0
        elif label.startswith("2p"):
            l = 1
        else:
            l = 2
        records.append({
            "label": label,
            "shell": shell,
            "principal_quantum_number": n,
            "orbital_l": l,
            "color_hex": color,
            "boundary_a0": boundary,
            "radial_nodes": radial_nodes,
            "angular_nodes": l,
            "node_ids": node_ids,
            "radial_node_expected": n - l - 1,
            "node_check_pass": radial_nodes == n - l - 1,
            "most_probable_radius_a0": rmp,
            "sampler": "xorshift32 + radial CDF inverse + |Y|^2 rejection",
            "deterministic_seed": 2654435769,
        })
    write_json(CHEM_DATA / "DT-orbital-catalog.json", {
        "schema_version": 1,
        "table_id": "DT-orbital-catalog",
        "source": "reference interactive demo design; analytic hydrogenic distributions",
        "note": "point density = probability density; seed fixed for reproducible validation",
        "fields": {
            "boundary_a0": "Bohr radii; 0 means no single spherical boundary (p/d lobes)",
            "most_probable_radius_a0": "Bohr radii",
            "color_hex": "RRGGBB",
        },
        "orbitals": records,
    })


def gen_fingerprints() -> None:
    """Element spectral fingerprints for the spectrum demo (NIST ASD reference values)."""
    data = {
        "H": [
            (102.6, 0.9), (121.6, 1.0), (410.2, 0.55), (434.0, 0.70),
            (486.1, 0.85), (656.3, 1.0), (1282.0, 0.60), (1875.0, 0.50),
        ],
        "Na": [
            (330.3, 0.30), (498.3, 0.25), (515.3, 0.25), (568.8, 0.40),
            (589.0, 1.00), (589.6, 0.95), (615.4, 0.30),
        ],
        "Hg": [
            (253.7, 0.50), (404.7, 0.50), (435.8, 0.75),
            (546.1, 0.90), (577.0, 0.70), (579.1, 0.70),
        ],
    }
    name_keys = {"H": "spectrum.element.hydrogen", "Na": "spectrum.element.sodium",
                 "Hg": "spectrum.element.mercury"}
    records = []
    for symbol, lines in data.items():
        entries = []
        for wl, intensity in lines:
            entries.append({
                "wavelength_nm": wl,
                "relative_intensity": intensity,
                "band": "ultraviolet" if wl < 380 else ("infrared" if wl > 780 else "visible"),
            })
        records.append({
            "symbol": symbol,
            "display_name_key": name_keys[symbol],
            "lines": entries,
        })
    write_json(CHEM_DATA / "DT-spectral-fingerprints.json", {
        "schema_version": 1,
        "table_id": "DT-spectral-fingerprints",
        "source": "NIST Atomic Spectra Database (reference demo values)",
        "fields": {
            "wavelength_nm": "nanometer (vacuum)",
            "relative_intensity": "dimensionless 0..1",
        },
        "visible_range_nm": [380, 780],
        "elements": records,
    })


def gen_electronegativity() -> None:
    """Pauling electronegativity table + substituent electronic effects (CHEM-BOND)."""
    en = {
        "H": 2.20, "Li": 0.98, "Be": 1.57, "B": 2.04, "C": 2.55, "N": 3.04, "O": 3.44,
        "F": 3.98, "Na": 0.93, "Mg": 1.31, "Al": 1.61, "Si": 1.90, "P": 2.19, "S": 2.58,
        "Cl": 3.16, "K": 0.82, "Ca": 1.00, "Fe": 1.83, "Cu": 1.90, "Zn": 1.65,
        "Br": 2.96, "Ag": 1.93, "Au": 2.54, "Hg": 2.00, "I": 2.66,
    }
    write_json(CHEM_DATA / "DT-electronegativity.json", {
        "schema_version": 1,
        "table_id": "DT-electronegativity",
        "source": "Pauling electronegativity scale (IUPAC teaching values)",
        "scale": "Pauling, dimensionless",
        "bond_type_thresholds": {"nonpolar_lt": 0.4, "polar_lt": 1.7, "ionic_gte": 1.7},
        "elements": [{"symbol": k, "electronegativity": v} for k, v in en.items()],
    })

    groups = [
        ("-NO2", "withdrawing", 1.6, "-I/-M"), ("-CN", "withdrawing", 1.3, "-I/-M"),
        ("-CHO", "withdrawing", 1.1, "-I/-M"), ("-COOH", "withdrawing", 1.2, "-I/-M"),
        ("-COOR", "withdrawing", 1.0, "-I/-M"), ("-COR", "withdrawing", 1.0, "-I/-M"),
        ("-F", "withdrawing", 1.0, "-I/+M"), ("-Cl", "withdrawing", 0.8, "-I/+M"),
        ("-Br", "withdrawing", 0.7, "-I/+M"), ("-OH", "donating", 0.7, "+M/-I"),
        ("-OR", "donating", 0.8, "+M/-I"), ("-NH2", "donating", 1.0, "+M/-I"),
        ("-NHR", "donating", 1.0, "+M/-I"), ("-CH3", "donating", 0.3, "+I"),
        ("-C2H5", "donating", 0.35, "+I"), ("-H", "neutral", 0.0, "ref"),
    ]
    write_json(CHEM_DATA / "DT-substituent-effects.json", {
        "schema_version": 1,
        "table_id": "DT-substituent-effects",
        "source": "organic chemistry qualitative inductive/mesomeric effect strengths",
        "inductive_decay_alpha": 0.5,
        "color_map": {
            "delta_negative_rgb": [0.95, 0.20, 0.18],
            "delta_positive_rgb": [0.20, 0.45, 0.95],
            "neutral_rgb": [0.55, 0.57, 0.60],
            "note": "delta-minus (electron-rich/withdrawing) = red; delta-plus (electron-poor/donating) = blue",
        },
        "groups": [
            {"group_id": g, "kind": k, "strength": s, "label": lab} for g, k, s, lab in groups
        ],
    })


def gen_skeletal_examples() -> None:
    """Skeletal-formula (SMILES subset) examples: terminal-H, branches, carbon rings, aromatic."""
    examples = [
        ("C", "甲烷", "单个尖端碳补 4 氢", "CH4", "nonpolar"),
        ("CC", "乙烷", "两个端点各补 3 氢", "C2H6", "nonpolar"),
        ("CCC", "丙烷", "链中间碳补 2 氢", "C3H8", "nonpolar"),
        ("CC(C)O", "异丙醇", "分支碳 + 羟基，O-H 由价键补", "C3H8O", "polar"),
        ("C1CCCCC1", "环己烷", "碳环闭合，每碳 2 氢", "C6H12", "nonpolar"),
        ("c1ccccc1", "苯", "芳香碳环，每碳 1 氢（芳香键 1.5）", "C6H6", "nonpolar"),
        ("CCO", "乙醇", "羟基端 δ− 红 / 碳链端 δ+ 蓝", "C2H6O", "polar"),
        ("CC(=O)O", "乙酸", "羰基/羧基强吸电子", "C2H4O2", "polar"),
        ("c1ccccc1O", "苯酚", "芳香环 + 推电子羟基", "C6H6O", "polar"),
        ("C#N", "氰化氢(片段)", "三键 + 强吸电子 N", "CHN", "polar"),
    ]
    records = []
    for smi, name_zh, note, formula, polarity in examples:
        records.append({
            "smiles": smi,
            "display_name_zh": name_zh,
            "note": note,
            "expected_formula": formula,
            "polarity": polarity,
        })
    write_json(CHEM_DATA / "DT-skeletal-examples.json", {
        "schema_version": 1,
        "table_id": "DT-skeletal-examples",
        "source": "organic chemistry skeletal formulas (SMILES subset representation)",
        "note": "expected_formula is the validation target for GwsOrganicStructure.HillNotation",
        "fields": {
            "smiles": "SMILES subset text",
            "expected_formula": "Hill notation validation target",
        },
        "examples": records,
    })


def main() -> None:
    CHEM_DATA.mkdir(parents=True, exist_ok=True)
    gen_elements()
    gen_spectra()
    gen_orbitals()
    gen_orbital_catalog()
    gen_fingerprints()
    gen_electronegativity()
    gen_skeletal_examples()
    gen_experiments()
    print("lab data generation done")


if __name__ == "__main__":
    main()
