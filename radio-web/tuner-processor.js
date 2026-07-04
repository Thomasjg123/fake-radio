// AudioWorkletProcessor: real-time AM radio tuner
// Takes two station audio inputs, modulates with carriers,
// sums into virtual air, then demodulates at tune frequency.

class TunerProcessor extends AudioWorkletProcessor {
    constructor() {
        super();
        this.tuneFreq = 5000;
        this.carrier1 = 5000;
        this.carrier2 = 15000;

        // Accumulated phases for continuous carriers
        this.phase1 = 0;
        this.phase2 = 0;
        this.phaseTune = 0;

        // 4th-order Butterworth LPF at 4.5 kHz
        // Biquad sections (b0,b1,b2,a1,a2)
        this.lpfSections = [
            { b0: 8.891776808128737e-02, b1: 1.778355361625747e-01, b2: 8.891776808128737e-02,
              a1: -1.435343375245157e+00, a2: 7.910144475703065e-01,
              x1: 0, x2: 0, y1: 0, y2: 0 },
            { b0: 7.452807548815325e-02, b1: 1.490561509763065e-01, b2: 7.452807548815325e-02,
              a1: -1.203059655342430e+00, a2: 5.011719572950432e-01,
              x1: 0, x2: 0, y1: 0, y2: 0 },
            { b0: 6.631435080027281e-02, b1: 1.326287016005456e-01, b2: 6.631435080027281e-02,
              a1: -1.070470684979848e+00, a2: 3.357280881809390e-01,
              x1: 0, x2: 0, y1: 0, y2: 0 },
            { b0: 6.258166035754580e-02, b1: 1.251633207150916e-01, b2: 6.258166035754580e-02,
              a1: -1.010216220496313e+00, a2: 2.605428619264961e-01,
              x1: 0, x2: 0, y1: 0, y2: 0 },
        ];

        // DC-blocking HPF (1st-order, 10 Hz)
        this.hpf_b0 = 9.992881277161200e-01;
        this.hpf_b1 = -9.992881277161200e-01;
        this.hpf_a1 = -9.985762554322400e-01;
        this.hpf_x1 = 0;
        this.hpf_y1 = 0;

        this.port.onmessage = (e) => {
            if (e.data.frequency !== undefined) {
                this.tuneFreq = e.data.frequency;
            }
        };
    }

    processBiquad(section, x) {
        const y = section.b0 * x + section.b1 * section.x1 + section.b2 * section.x2
                - section.a1 * section.y1 - section.a2 * section.y2;
        section.x2 = section.x1;
        section.x1 = x;
        section.y2 = section.y1;
        section.y1 = y;
        return y;
    }

    process(inputs, outputs) {
        const station1 = inputs[0];
        const station2 = inputs[1];
        const output = outputs[0];

        if (!station1 || !station1.length || !station1[0] || !station1[0].length) return true;
        if (!station2 || !station2.length || !station2[0] || !station2[0].length) return true;

        // Mix stereo inputs to mono
        const s1 = station1[0];
        const s2 = station2[0];
        const out = output[0];

        // Use whatever block size the engine gave us — don't assume 128.
        // 128 is the common render quantum, but the spec says use
        // output[0].length to be safe.
        const n = out.length;

        for (let i = 0; i < n; i++) {
            // Generate carriers with continuous phase
            const car1 = Math.cos(this.phase1);
            const car2 = Math.cos(this.phase2);
            const tuneCar = Math.cos(this.phaseTune);

            // Modulate: (1 + audio) * carrier
            const mod1 = (1.0 + s1[i]) * car1;
            const mod2 = (1.0 + s2[i]) * car2;

            // Virtual air = sum of both stations
            const air = mod1 + mod2;

            // Demodulate: multiply by tune carrier
            let s = air * tuneCar;

            // DC-blocking HPF
            const hpfOut = s * this.hpf_b0 + this.hpf_x1 * this.hpf_b1 - this.hpf_y1 * this.hpf_a1;
            this.hpf_x1 = s;
            this.hpf_y1 = hpfOut;
            s = hpfOut;

            // LPF: 4 biquad sections
            for (const sec of this.lpfSections) {
                s = this.processBiquad(sec, s);
            }

            // Scale output (demodulated signal at ~0.5 amplitude, scale to full)
            out[i] = s * 2.0;

            // Advance phases
            const dt = 2.0 * Math.PI / sampleRate;
            this.phase1 += this.carrier1 * dt;
            this.phase2 += this.carrier2 * dt;
            this.phaseTune += this.tuneFreq * dt;
        }

        return true;
    }
}

registerProcessor('tuner-processor', TunerProcessor);
