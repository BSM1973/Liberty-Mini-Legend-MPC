from pathlib import Path
import zipfile,json,csv,io
p=Path("plugins/MiniLegend")
manifest=json.loads((p/"plugin.json").read_text())
archives=list((p/"dist").glob("*.zip"))
assert len(archives)==1,archives
folder="Liberty Music Software - VST - Liberty Mini Legend/"
with zipfile.ZipFile(archives[0]) as z:
 assert z.testzip() is None
 approval=json.loads(z.read("Documentation/analog-master-approval.json"))
 assert approval["version"]==manifest["version"]=="1.0.0"
 assert approval["status"]=="software_checks_passed" and approval["phase_0_6_authorized"] is True and approval["phase_0_7_authorized"] is True and approval["phase_0_8_authorized"] is True and approval["development_through_final_authorized"] is True
 assert approval["physical_mpc_approved"] is False and approval["listening_approved"] is False
 assert approval["release_channel"]=="RC2" and approval["commercial_release"] is False
 import os
 provenance=json.loads(z.read("Documentation/PROVENANCE-RC.json"))
 assert provenance=={"version":manifest["version"],"release_channel":"RC2","source_commit":os.environ["GITHUB_SHA"],"sdk_commit":"e78bad508a305a92443758eb2bc8b428e9e7a687","commercial_release":False,"physical_mpc_approved":False,"listening_approved":False}
 assert "v1.0.0 RC2" in z.read("Documentation/INSTALLATION-MPC.md").decode("utf-8").splitlines()[0]
 assert "v1.0.0 RC2" in z.read("Documentation/RECETTE-MPC.md").decode("utf-8").splitlines()[1]
 assert approval["professional_workflow"]=={"preset_cases":603,"state_security_cases":216,"browser_cases":156,"qlink_slots":224,"cross_host_cases":324,"software_only":True}
 assert approval["gain"]["cases"]==603 and approval["gain"]["max_abs_residual_db"]<.06
 assert approval["gain"]["max_peak_dbfs"]<=-3+1e-5 and approval["gain"]["max_waveform_error"]<2e-6
 assert approval["transition_cases"]==12 and approval["factory_cases"]==4824 and approval["endurance_cases"]==12
 assert "Documentation/APPROBATION-MOTEUR-ANALOGIQUE.md" in z.namelist()
 names=set(z.namelist())
 for name in ("meter_off.png","meter_peak.png","meter_rms.png"):assert folder+"Plugin Skins/"+name in names
 assert "Documentation/SELECTEURS-6-POSITIONS.png" in names
 assert "Documentation/7-INTERFACES-QC.png" in names
 assert "Documentation/RECETTE-MPC.md" in names
 assert "Documentation/APPROBATION-GRAPHIQUE.md" in names
 assert "Documentation/MOTEUR-VCO.md" in names
 assert "Documentation/FILTRE-LADDER.md" in names
 assert "Documentation/MIXEUR-ANALOGIQUE.md" in names
 assert "Documentation/CONTOURS-ANALOGIQUES.md" in names
 for name,count in (("vco-spectrum.csv",324),("vco-pitch.csv",27),("vco-phase.csv",18),("vco-cpu.csv",12),("vco-thermal.csv",216),("vco-character.csv",108),("vco-transitions.csv",90),("vco-vintage-spectrum.csv",216),("vco-calibration.csv",324),("vco-osc3.csv",24),("vco-core-cpu.csv",12),("vco-final-factory.csv",1809),("vco-final-stress.csv",12),("ladder-response.csv",81),("ladder-stress.csv",9),("ladder-cutoff-map.csv",300),("ladder-compensation.csv",15),("ladder-modulation.csv",15),("ladder-cpu.csv",12),("ladder-saturation-spectrum.csv",36),("ladder-saturation-stress.csv",9),("ladder-resonance-decay.csv",9),("ladder-listening.csv",6),("ladder-final-factory.csv",3618),("ladder-final-stress.csv",12),("ladder-pole-study.csv",45),("ladder-stage-check.csv",72),("ladder-solver-cpu.csv",18),("mixer-foundation-spectrum.csv",90),("mixer-foundation-routing.csv",30),("mixer-gain-curve.csv",132),("mixer-gain-harmonics.csv",60),("mixer-gain-routing.csv",30),("mixer-gain-cpu.csv",12),("feedback-circuit-response.csv",60),("feedback-circuit-stress.csv",9),("feedback-circuit-routing.csv",54),("noise-octaves.csv",72),("noise-levels.csv",12),("noise-routing.csv",12),("noise-cpu.csv",12),("mixer-final-factory.csv",4824),("mixer-final-stress.csv",12),("mixer-final-noise-cpu.csv",12),("contour-foundation-timing.csv",72),("contour-foundation-routing.csv",12),("contour-foundation-cpu.csv",12),("vintage-contour-curves.csv",144),("vintage-contour-midi.csv",6),("vintage-contour-factory.csv",1809),("vca-transfer.csv",450),("vca-harmonics.csv",54),("vca-routing.csv",18),("vca-factory.csv",1206),("precise-notes-midi.csv",108),("precise-notes-factory.csv",1206),("precise-notes-offsets.csv",3),("contour-final-factory.csv",4824),("contour-final-endurance.csv",12),("contour-final-spectrum.csv",24),("contour-final-cache.csv",12),("analog-level-bank.csv",603),("analog-level-ablation.csv",180),("analog-level-listening.csv",6),("analog-gain-factory.csv",603),("analog-gain-transitions.csv",12),("lab-tolerance-pitch.csv",45),("lab-tolerance-transitions.csv",12),("lab-tolerance-factory.csv",1809),("analog-age-profiles.csv",135),("analog-age-transitions.csv",12),("analog-age-factory.csv",2412),("lab-thermal-model.csv",432),("lab-thermal-transitions.csv",12),("lab-thermal-factory.csv",1809),("lab-thermal-spectrum.csv",9),("lab-modulation-tempo.csv",252),("lab-modulation-adsr.csv",36),("lab-modulation-matrix.csv",240),("lab-modulation-stress.csv",12),("lab-modulation-factory.csv",1809),("lab-final-factory.csv",9045),("lab-final-extended.csv",90),("arp-repeatable.csv",300),("arp-seek.csv",12),("arp-transport-grid.csv",252),("arp-transport-host.csv",12),("arp-transport-clock.csv",9),("arp-articulation.csv",72),("arp-articulation-factory.csv",300),("arp-pattern-hold.csv",12),("arp-pattern-transition.csv",300),("arp-final-patterns.csv",1500),("arp-final-custom.csv",60),("arp-final-presets.csv",1206),("arp-final-endurance.csv",12),("fx-final-modules.csv",72),("fx-final-routing.csv",9),("fx-final-delay.csv",3),("fx-advanced.csv",72),("fx-saturation-cache.csv",12),("fx-master.csv",36),("workflow-presets.csv",603),("workflow-state-security.csv",216),("workflow-browser.csv",156),("workflow-qlinks.csv",224),("workflow-master.csv",324),("lab-final-endurance.csv",12),("lab-final-pitch.csv",135),("lab-final-listening.csv",6),("lab-final-cpu-baseline.csv",18),("lab-final-cpu-current.csv",18)):
  rows=list(csv.DictReader(io.StringIO(z.read("Documentation/"+name).decode("utf-8"))))
  assert len(rows)==count,(name,len(rows))
 ladder=list(csv.DictReader(io.StringIO(z.read("Documentation/ladder-response.csv").decode("utf-8"))))
 cutoff=[r for r in ladder if r["resonance"]=="0" and float(r["cutoff_hz"])==float(r["frequency_hz"])]
 assert len(cutoff)==9 and all(abs(float(r["gain_db"])+3.01029995664)<.02 for r in cutoff)
 assert all(int(r["recoveries"])==0 for r in csv.DictReader(io.StringIO(z.read("Documentation/ladder-stress.csv").decode("utf-8"))))
 cutoff_map=list(csv.DictReader(io.StringIO(z.read("Documentation/ladder-cutoff-map.csv").decode("utf-8"))))
 assert all(abs(float(r["error_db"]))<.05 for r in cutoff_map)
 assert all(int(r["recoveries"])==0 for r in csv.DictReader(io.StringIO(z.read("Documentation/ladder-modulation.csv").decode("utf-8"))))
 factory=list(csv.DictReader(io.StringIO(z.read("Documentation/vco-final-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(3)}
 import math
 modules=list(csv.DictReader(io.StringIO(z.read("Documentation/fx-final-modules.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["effect"]),int(r["order"])) for r in modules}=={(rate,e,o) for rate in (44100,48000,96000) for e in range(8) for o in range(3)}
 assert all(float(r["difference"])>1e-6 and 0<=float(r["peak"])<16 and int(r["bypass_exact"])==1 and int(r["reset_exact"])==1 and float(r["ns_per_sample"])>0 for r in modules)
 routing=list(csv.DictReader(io.StringIO(z.read("Documentation/fx-final-routing.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["order"])) for r in routing}=={(rate,o) for rate in (44100,48000,96000) for o in range(3)}
 assert all(int(r["dry_transition"])==1 and int(r["tail_cleared"])==1 and int(r["capacity_stable"])==1 and 0<=float(r["peak"])<16 for r in routing)
 delays=list(csv.DictReader(io.StringIO(z.read("Documentation/fx-final-delay.csv").decode("utf-8"))))
 assert {int(r["host_rate"]) for r in delays}=={44100,48000,96000}
 assert all(int(r["comparisons"])==200000 and float(r["max_error"])==0 and float(r["reference_ns"])>0 and float(r["optimized_ns"])>0 for r in delays)
 assert approval["arp_final"]["pattern_cases"]==1500 and approval["arp_final"]["pattern_steps"]==48000
 assert approval["arp_final"]["custom_cases"]==60 and approval["arp_final"]["preset_cases"]==1206 and approval["arp_final"]["endurance_cases"]==12 and approval["arp_final"]["legacy_bit_exact"] is True
 pattern_hold=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-pattern-hold.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in pattern_hold}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(int(r["checks"])==8 and int(r["held_after_panic"])==0 and float(r["peak"])<=1 and float(r["ns_per_host_sample"])>0 for r in pattern_hold)
 pattern_transition=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-pattern-transition.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["category"]),int(r["variation"])) for r in pattern_transition}=={(rate,c,v) for rate in (44100,48000,96000) for c in range(1,11) for v in range(10)}
 assert all(int(r["deferred"])==1 and int(r["committed"])==1 and float(r["peak"])<=1 for r in pattern_transition)
 articulation=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-articulation.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"]),int(r["note_engine"]),int(r["contour_mode"])) for r in articulation}=={(rate,b,n,c) for rate in (44100,48000,96000) for b in (32,64,128,512) for n in (0,1) for c in range(3)}
 assert all(int(r["tie_checks"])==2 and int(r["held_after_panic"])==0 and float(r["peak"])<=1 and float(r["gain_error"])<1e-5 and float(r["ns_per_host_sample"])>0 for r in articulation)
 art_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-articulation-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["category"]),int(r["variation"])) for r in art_factory}=={(rate,c,v) for rate in (44100,48000,96000) for c in range(10) for v in range(10)}
 assert all(int(r["steps_checked"])==32 and float(r["peak"])<=1 and int(r["held_after_stop"])==0 for r in art_factory)
 grid=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-transport-grid.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["division"]),int(r["swing_percent"]),int(r["bpm"])) for r in grid}=={(rate,d,s,b) for rate in (44100,48000,96000) for d in range(7) for s in (0,25,50,75) for b in (60,120,180)}
 assert all(int(r["checks"])==96 and float(r["max_fraction_error"])<1e-7 for r in grid)
 host=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-transport-host.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in host}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(int(r["checks"])==12 and int(r["state_ok"])==1 for r in host)
 clock=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-transport-clock.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["bpm"])) for r in clock}=={(rate,b) for rate in (44100,48000,96000) for b in (60,120,180)}
 assert all(float(r["precise_error_beats"])<1e-9 and float(r["precise_error_beats"])<=float(r["legacy_error_beats"])+1e-12 for r in clock)
 arp_fixed=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-repeatable.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["category"]),int(r["variation"])) for r in arp_fixed}=={(rate,c,v) for rate in (44100,48000,96000) for c in range(10) for v in range(10)}
 assert all(0<int(r["active_steps"])<=32 and int(r["notes_checked"])==64 for r in arp_fixed)
 arp_seek=list(csv.DictReader(io.StringIO(z.read("Documentation/arp-seek.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in arp_seek}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(int(r["seek_checks"])==6 and int(r["state_ok"])==1 for r in arp_seek)
 import wave
 assert approval["lab_final"]["factory_cases"]==9045 and approval["lab_final"]["endurance_cases"]==12 and approval["lab_final"]["pitch_cases"]==135
 assert approval["lab_final"]["extended_cases"]==90 and approval["lab_final"]["unresolved_floor_cases"]==0
 assert approval["lab_final"]["listening_pairs"]==6 and approval["lab_final"]["cpu_cases_per_version"]==18
 for program in (0,152,157,183,187,194):
  for mode in ("A-brut","B-brut","A-egalise","B-egalise"):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-LABO/p{program}-{mode}.wav")),"rb") as w:
    assert (w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes())==(2,3,48000,96000)
 mod_tempo=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-modulation-tempo.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["lfo"]),int(r["division"]),int(r["bpm"])) for r in mod_tempo}=={(rate,j,d,b) for rate in (44100,48000,96000) for j in range(4) for d in range(7) for b in (60,120,180)}
 assert all(0<=float(r["max_wave_error"])<.0002 for r in mod_tempo)
 mod_adsr=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-modulation-adsr.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["envelope"]),int(r["duration_ms"])) for r in mod_adsr}=={(rate,j,d) for rate in (44100,48000,96000) for j in range(4) for d in (10,30,70)}
 assert all(0<=float(r["max_value_error"])<.00002 and float(r["final_value"])==0 for r in mod_adsr)
 mod_matrix=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-modulation-matrix.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["route"]),int(r["destination"])) for r in mod_matrix}=={(rate,j,d) for rate in (44100,48000,96000) for j in range(16) for d in range(5)}
 assert all(0<=float(r["gain_error"])<1e-6 and 0<=float(r["max_gain_step"])<.002 for r in mod_matrix)
 mod_stress=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-modulation-stress.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in mod_stress}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(float(r["peak"])<=1 and int(r["held_after_panic"])==0 and float(r["max_route_gain"])<=1+1e-8 for r in mod_stress)
 mod_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-modulation-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in mod_factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(3)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in mod_factory)
 thermal=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-thermal-model.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["oscillator"]),int(r["mode"]),int(r["age_percent"]),int(r["seconds"])) for r in thermal}=={(rate,j,m,a,t) for rate in (44100,48000,96000) for j in range(3) for m in range(4) for a in (0,100) for t in (0,1,10,30,60,120)}
 assert all(math.isfinite(float(r["cents"])) and abs(float(r["cents"]))<=25+1e-10 for r in thermal)
 thermal_trans=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-thermal-transitions.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in thermal_trans}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(0<=float(r["max_step"])<=.05/(int(r["host_rate"])*.03)+1e-12 and float(r["final_error"])==0 for r in thermal_trans)
 thermal_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-thermal-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in thermal_factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(3)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in thermal_factory)
 thermal_spectrum=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-thermal-spectrum.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["mode"])) for r in thermal_spectrum}=={(rate,m) for rate in (44100,48000,96000) for m in range(3)}
 assert all(math.isfinite(float(r["centroid_hz"])) and float(r["centroid_hz"])>0 and 0<=float(r["harmonic_band_ratio"])<=1 for r in thermal_spectrum)
 age=list(csv.DictReader(io.StringIO(z.read("Documentation/analog-age-profiles.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["profile"]),int(r["age_percent"]),int(r["component"])) for r in age}=={(rate,p,a,j) for rate in (44100,48000,96000) for p in range(3) for a in (0,50,100) for j in range(5)}
 assert all(math.isfinite(float(r["actual_ratio"])) and abs(float(r["error"]))<1e-12 for r in age)
 age_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/analog-age-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in age_factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(4)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in age_factory)
 age_trans=list(csv.DictReader(io.StringIO(z.read("Documentation/analog-age-transitions.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in age_trans}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(float(r["max_step"])<=.18/(int(r["host_rate"])*.03)+1e-12 and float(r["final_error"])==0 for r in age_trans)
 lab=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-tolerance-pitch.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["oscillator"]),int(r["requested_cents"])) for r in lab}=={(rate,j,c) for rate in (44100,48000,96000) for j in range(3) for c in (-20,-10,0,10,20)}
 assert all(abs(float(r["phase_error_cents"]))<.02 and abs(float(r["other_gain_error"]))<1e-12 for r in lab)
 lab_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-tolerance-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in lab_factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(3)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in lab_factory)
 lab_transitions=list(csv.DictReader(io.StringIO(z.read("Documentation/lab-tolerance-transitions.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in lab_transitions}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(0<=float(r["max_step"])<=(2**(20/1200)-2**(-20/1200))/(int(r["host_rate"])*.030)+1e-12 and float(r["final_gain"])==1 for r in lab_transitions)
 assert "Documentation/LABO-ANALOGIQUE.md" in z.namelist()
 gain=list(csv.DictReader(io.StringIO(z.read("Documentation/analog-gain-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"])) for r in gain}=={(rate,p) for rate in (44100,48000,96000) for p in range(201)}
 assert all(abs(float(r["residual_db"]))<.06 and float(r["peak_dbfs"])<=-3+1e-5 and float(r["waveform_error"])<2e-6 for r in gain)
 transitions=list(csv.DictReader(io.StringIO(z.read("Documentation/analog-gain-transitions.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in transitions}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(float(r["max_gain_step"])<.003 and float(r["final_gain"])==1 for r in transitions)
 levels=list(csv.DictReader(io.StringIO(z.read("Documentation/analog-level-bank.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"])) for r in levels}=={(rate,p) for rate in (44100,48000,96000) for p in range(201)}
 assert all(math.isfinite(float(r["delta_db"])) and float(r["candidate_peak_dbfs"])<=-3+1e-8 for r in levels)
 ablation=list(csv.DictReader(io.StringIO(z.read("Documentation/analog-level-ablation.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in ablation}=={(rate,p,m) for rate in (44100,48000,96000) for p in (0,152,157,183,187,194) for m in range(10)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 for r in ablation)
 import wave
 for row in csv.DictReader(io.StringIO(z.read("Documentation/analog-level-listening.csv").decode("utf-8"))):
  assert abs(float(row["matched_delta_db"]))<1e-6 and float(row["matched_peak_dbfs"])<=-3+1e-8
  for kind in ("historique-brut","analogique-brut","historique-egalise","analogique-egalise"):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-NIVEAUX/p{row['program']}-{kind}.wav")),"rb") as w:
    assert w.getnchannels()==2 and w.getsampwidth()==3 and w.getframerate()==48000 and w.getnframes()==96000
 final=list(csv.DictReader(io.StringIO(z.read("Documentation/contour-final-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in final}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(8)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and math.isfinite(float(r["delta_db"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in final)
 endurance=list(csv.DictReader(io.StringIO(z.read("Documentation/contour-final-endurance.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["block_size"])) for r in endurance}=={(rate,b) for rate in (44100,48000,96000) for b in (32,64,128,512)}
 assert all(int(r["recoveries"])==0 and float(r["tail_energy"])<1e-7 and int(r["held_after_panic"])==0 for r in endurance)
 assert all(float(r["cached_ns"])>0 and float(r["reference_ns"])>0 for r in csv.DictReader(io.StringIO(z.read("Documentation/contour-final-cache.csv").decode("utf-8"))))
 notes=list(csv.DictReader(io.StringIO(z.read("Documentation/precise-notes-midi.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["priority"]),int(r["legato"]),int(r["contour"]),int(r["glide_ms"])) for r in notes}=={(rate,p,l,c,g) for rate in (44100,48000,96000) for p in range(3) for l in range(2) for c in range(3) for g in (0,100)}
 assert all(int(r["held_after_panic"])==0 and float(r["max_pitch_error"])<.0002 for r in notes)
 notes_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/precise-notes-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in notes_factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(2)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in notes_factory)
 vca=list(csv.DictReader(io.StringIO(z.read("Documentation/vca-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in vca}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(2)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in vca)
 assert all(float(r["tail_energy"])<1e-7 for r in csv.DictReader(io.StringIO(z.read("Documentation/vca-routing.csv").decode("utf-8"))))
 import wave
 for contour in range(3):
  for mode in range(2):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-VCA/vca-{contour}-{mode}.wav")),"rb") as w:
    assert w.getnchannels()==2 and w.getsampwidth()==2 and w.getframerate()==48000 and w.getnframes()==48000
 vintage=list(csv.DictReader(io.StringIO(z.read("Documentation/vintage-contour-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in vintage}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(3)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in vintage)
 contours=list(csv.DictReader(io.StringIO(z.read("Documentation/contour-foundation-timing.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["contour"]),float(r["ms"]),round(float(r["sustain"]),3)) for r in contours}=={(rate,j,ms,s) for rate in (44100,48000,96000) for j in range(2) for ms in (1,5,50,5000) for s in (0,.4,1)}
 assert all(float(r["max_error_ms"])<=1000/(2*int(r["host_rate"]))+1e-9 for r in contours)
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["tail_energy"])<1e-7 for r in csv.DictReader(io.StringIO(z.read("Documentation/contour-foundation-routing.csv").decode("utf-8"))))
 mixer_final=list(csv.DictReader(io.StringIO(z.read("Documentation/mixer-final-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in mixer_final}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(8)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and math.isfinite(float(r["relative_rms_db"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in mixer_final)
 assert all(int(r["recoveries"])==0 and float(r["muted_tail_energy"])<1e-7 for r in csv.DictReader(io.StringIO(z.read("Documentation/mixer-final-stress.csv").decode("utf-8"))))
 noise=list(csv.DictReader(io.StringIO(z.read("Documentation/noise-levels.csv").decode("utf-8"))))
 assert all(.22<float(r["rms"])<.28 and abs(float(r["mean"]))<.035 for r in noise if r["mode"]=="1")
 assert all(float(r["muted_tail_energy"])<1e-7 and float(r["peak_dbfs"])<=1e-8 for r in csv.DictReader(io.StringIO(z.read("Documentation/noise-routing.csv").decode("utf-8"))))
 feedback=list(csv.DictReader(io.StringIO(z.read("Documentation/feedback-circuit-routing.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["configuration"]),int(r["level"]),int(r["mode"])) for r in feedback}=={(rate,c,l,m) for rate in (44100,48000,96000) for c in range(3) for l in (0,5,10) for m in range(2)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["tail_energy"])<1e-7 for r in feedback)
 assert all(int(r["recoveries"])==0 for r in csv.DictReader(io.StringIO(z.read("Documentation/feedback-circuit-stress.csv").decode("utf-8"))))
 mixer=list(csv.DictReader(io.StringIO(z.read("Documentation/mixer-foundation-routing.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["source"]),int(r["mode"])) for r in mixer}=={(rate,s,m) for rate in (44100,48000,96000) for s in range(5) for m in range(2)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 for r in mixer)
 ladder_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/ladder-final-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in ladder_factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(6)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in ladder_factory)
 assert all(int(r["recoveries"])==0 for r in csv.DictReader(io.StringIO(z.read("Documentation/ladder-final-stress.csv").decode("utf-8"))))
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in factory)
 for name in ("vco-calibration.csv","vco-osc3.csv"):
  assert all(abs(float(r["error_cents"]))<.05 for r in csv.DictReader(io.StringIO(z.read("Documentation/"+name).decode("utf-8"))))
 notes=list(csv.DictReader(io.StringIO(z.read("Documentation/precise-notes-midi.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["priority"]),int(r["legato"]),int(r["contour"]),int(r["glide_ms"])) for r in notes}=={(rate,p,l,c,g) for rate in (44100,48000,96000) for p in range(3) for l in range(2) for c in range(3) for g in (0,100)}
 assert all(int(r["held_after_panic"])==0 and float(r["max_pitch_error"])<.0002 for r in notes)
 notes_factory=list(csv.DictReader(io.StringIO(z.read("Documentation/precise-notes-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in notes_factory}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(2)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in notes_factory)
 vca=list(csv.DictReader(io.StringIO(z.read("Documentation/vca-factory.csv").decode("utf-8"))))
 assert {(int(r["host_rate"]),int(r["program"]),int(r["mode"])) for r in vca}=={(rate,p,m) for rate in (44100,48000,96000) for p in range(201) for m in range(2)}
 assert all(math.isfinite(float(r["rms_dbfs"])) and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in vca)
 assert all(float(r["tail_energy"])<1e-7 for r in csv.DictReader(io.StringIO(z.read("Documentation/vca-routing.csv").decode("utf-8"))))
 import wave
 for contour in range(3):
  for mode in range(2):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-VCA/vca-{contour}-{mode}.wav")),"rb") as w:
    assert w.getnchannels()==2 and w.getsampwidth()==2 and w.getframerate()==48000 and w.getnframes()==48000
 vintage=list(csv.DictReader(io.StringIO(z.read("Documentation/vco-vintage-spectrum.csv").decode("utf-8"))))
 high_vintage=[r for r in vintage if r["character"]=="1" and int(r["bin"])>=977]
 assert len(high_vintage)==36 and all(float(r["nonharmonic_power_ratio"])<1e-9 for r in high_vintage)
 assert "Documentation/CERTIFICATION-VCO.md" in names
 for name in ("ladder-saturation-stress.csv","ladder-resonance-decay.csv"):
  assert all(int(r["recoveries"])==0 for r in csv.DictReader(io.StringIO(z.read("Documentation/"+name).decode("utf-8"))))
 import wave
 for color in range(2):
  for mode in ("historique","precision"):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-BRUIT/{color}-{mode}.wav"))) as audio:
    assert (audio.getnchannels(),audio.getsampwidth(),audio.getframerate(),audio.getnframes())==(1,2,48000,48000)
 for source in range(5):
  for mode in ("original","calibre"):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-MIXEUR/source-{source}-{mode}.wav"))) as audio:
    assert (audio.getnchannels(),audio.getsampwidth(),audio.getframerate(),audio.getnframes())==(1,2,48000,48000)
 for k in range(3):
  for mode in ("lineaire","analogique"):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-LADDER/res-{k}-{mode}.wav"))) as audio:
    assert (audio.getnchannels(),audio.getsampwidth(),audio.getframerate(),audio.getnframes())==(1,2,48000,48000)
 for shape in range(6):
  for mode in ("neutre","vintage"):
   with wave.open(io.BytesIO(z.read(f"Documentation/ECOUTE-VCO/forme-{shape}-{mode}.wav"))) as audio:
    assert (audio.getnchannels(),audio.getsampwidth(),audio.getframerate(),audio.getnframes())==(1,2,48000,48000)
 thermal=list(csv.DictReader(io.StringIO(z.read("Documentation/vco-thermal.csv").decode("utf-8"))))
 assert all(abs(float(r["total_cents"]))<=float(r["depth_cents"])+1e-9 for r in thermal)
 spectrum=list(csv.DictReader(io.StringIO(z.read("Documentation/vco-spectrum.csv").decode("utf-8"))))
 high=[r for r in spectrum if r["mode"]=="2" and int(r["bin"])>=977]
 assert len(high)==36 and all(float(r["nonharmonic_power_ratio"])<1e-9 for r in high)
 pitches=list(csv.DictReader(io.StringIO(z.read("Documentation/vco-pitch.csv").decode("utf-8"))))
 assert all(abs(float(r["error_cents"]))<3 for r in pitches)
 assert "NON APPROUVÉ" in z.read("Documentation/APPROBATION-GRAPHIQUE.md").decode("utf-8")
 assert "Documentation/13-PAGES-QC.png" in names
 graphics=list(csv.DictReader(io.StringIO(z.read("Documentation/hardware-graphics.csv").decode("utf-8"))))
 assert len(graphics)==6 and sum(int(r["frames"]) for r in graphics)==520 and all(r["frames"]==r["unique_frames"] for r in graphics)
 assert "À tester" in z.read("Documentation/RECETTE-MPC.md").decode("utf-8")
 visual=z.read("Documentation/visual-qualification.csv").decode("utf-8").splitlines()
 assert len(visual)==14 and all(line.endswith(",0") for line in visual[1:])
 text_rows=list(csv.DictReader(io.StringIO(z.read("Documentation/text-qualification.csv").decode("utf-8"))))
 assert text_rows and all(float(r["remaining_px"])>=6 and int(r["tested_values"])>=1 for r in text_rows)
 assert len({r["page"] for r in text_rows if r["parameter"]=="486"})==13
 # Includes telemetry, all eight name rows and all eight favorite indicators.
 required={43,363,364,523,524}|set(range(73,77))|set(range(105,109))|set(range(177,193))|set(range(367,399))|set(range(507,523))
 assert required<={int(r["parameter"]) for r in text_rows}
 numeric=list(csv.DictReader(io.StringIO(z.read("Documentation/numeric-values.tsv").decode("utf-8")),delimiter="\t"))
 from collections import Counter
 counts=Counter(r["parameter"] for r in numeric)
 assert len(counts)>100 and all(r["display"] for r in numeric)
 checked=[r for r in text_rows if r["parameter"] in counts]
 assert checked and all(int(r["tested_values"])==counts[r["parameter"]] for r in checked)
 for report,rows in (("preset-levels-before.csv",201),("preset-levels-after.csv",603)):
  lines=z.read("Documentation/"+report).decode("utf-8").splitlines()
  assert len(lines)==rows+1,(report,len(lines))
  assert lines[0]=="program,name,rate_hz,rms_dbfs,peak_dbfs,correction_db"
 for page in ("PRINCIPAL","LABO","MODULATION","ADSR","MATRICE 01-08","MATRICE 09-16","ARPÉGIATEUR","PAS 17-32","MOTIFS","EFFETS","COULEUR","PRÉRÉGLAGES","RÉGLAGES"):
  for width in (1280,800):assert f"Documentation/{page}-{width}.png" in names
 for f in (manifest["file32"],manifest["file64"],"plugin.json","version.xml","Plugin Skins/TUI.json","Plugin Skins/Q-Links.json","Plugin Skins/knob.png","Plugin Skins/octave.png","Plugin Skins/wave.png"):
  assert folder+f in names,f
 for arch,elfclass,machine in [(manifest["file32"],1,40),(manifest["file64"],2,183)]:
  header=z.read(folder+arch)[:64]
  assert header[:4]==b"\x7fELF" and header[4]==elfclass and header[5]==1 and int.from_bytes(header[18:20],"little")==machine,arch
 print("PASS: one ZIP, ARM32/ARM64 ELF headers, native TUI and Q-Links")
