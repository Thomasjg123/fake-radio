// Radio Sim — Phase 5 Web Tuner
const SAMPLE_RATE = 44100;
const CARRIER_1 = 5000;
const CARRIER_2 = 15000;

let audioCtx = null;
let workletNode = null;
let source1 = null;
let source2 = null;
let isPlaying = false;

// DOM refs
const freqDisplay = document.getElementById('freqDisplay');
const tuneSlider = document.getElementById('tuneSlider');
const playBtn = document.getElementById('playBtn');
const statusEl = document.getElementById('status');
const led1 = document.getElementById('led1');
const led2 = document.getElementById('led2');

// ─── WAV decoder (handles 16-bit PCM RIFF) ─────────────────────────────────
async function loadWav(url) {
    const resp = await fetch(url);
    const buf = await resp.arrayBuffer();
    const dv = new DataView(buf);

    const riff = String.fromCharCode(dv.getUint8(0), dv.getUint8(1),
                                     dv.getUint8(2), dv.getUint8(3));
    if (riff !== 'RIFF') throw new Error('Not a RIFF file: ' + url);

    const channels = dv.getUint16(22, true);
    const sampleRate = dv.getUint32(24, true);
    const bitsPerSample = dv.getUint16(34, true);

    // Find data chunk
    let offset = 12;
    let dataOffset = 0, dataSize = 0;
    while (offset < buf.byteLength - 8) {
        const chunkId = String.fromCharCode(dv.getUint8(offset),   dv.getUint8(offset+1),
                                            dv.getUint8(offset+2), dv.getUint8(offset+3));
        const chunkSize = dv.getUint32(offset + 4, true);
        if (chunkId === 'data') {
            dataOffset = offset + 8;
            dataSize = chunkSize;
            break;
        }
        offset += 8 + chunkSize;
    }
    if (!dataSize) throw new Error('No data chunk: ' + url);

    // Read samples as float32 [-1, 1]
    const totalSamples = dataSize / (bitsPerSample / 8);
    const frames = totalSamples / channels;
    const mono = new Float32Array(frames);

    for (let f = 0; f < frames; f++) {
        let sum = 0;
        for (let ch = 0; ch < channels; ch++) {
            const idx = dataOffset + (f * channels + ch) * (bitsPerSample / 8);
            let sample;
            if (bitsPerSample === 16) {
                sample = dv.getInt16(idx, true) / 32768;
            } else if (bitsPerSample === 24) {
                sample = (dv.getInt32(idx, true) >> 8) / 8388608;
            } else {
                sample = dv.getFloat32(idx, true);
            }
            sum += sample;
        }
        mono[f] = sum / channels; // mix to mono
    }

    return { sampleRate, samples: mono, channels, bitsPerSample };
}

// ─── Create an AudioBuffer from raw samples ────────────────────────────────
function makeAudioBuffer(ctx, data) {
    const buf = ctx.createBuffer(1, data.samples.length, SAMPLE_RATE);
    buf.copyToChannel(data.samples, 0);
    return buf;
}

// ─── Start / stop audio ────────────────────────────────────────────────────
async function startAudio() {
    if (isPlaying) { stopAudio(); return; }

    try {
        statusEl.textContent = 'Initialising...';

        audioCtx = new AudioContext({ sampleRate: SAMPLE_RATE });

        // Load WAV files
        statusEl.textContent = 'Loading station1.wav...';
        const wav1 = await loadWav('../data/station1.wav');
        statusEl.textContent = 'Loading station2.wav...';
        const wav2 = await loadWav('../data/station2.wav');

        console.log(`Station 1: ${wav1.samples.length} samples @ ${wav1.sampleRate} Hz`);
        console.log(`Station 2: ${wav2.samples.length} samples @ ${wav2.sampleRate} Hz`);

        // Register AudioWorklet
        await audioCtx.audioWorklet.addModule('tuner-processor.js');

        // Create AudioWorkletNode
        workletNode = new AudioWorkletNode(audioCtx, 'tuner-processor', {
            numberOfInputs: 2,
            numberOfOutputs: 1,
            channelCount: 1,
            channelCountMode: 'explicit',
        });

        // Create looping sources
        const buf1 = makeAudioBuffer(audioCtx, wav1);
        const buf2 = makeAudioBuffer(audioCtx, wav2);

        source1 = audioCtx.createBufferSource();
        source1.buffer = buf1;
        source1.loop = true;
        source1.connect(workletNode, 0, 0);  // input 0 = station 1

        source2 = audioCtx.createBufferSource();
        source2.buffer = buf2;
        source2.loop = true;
        source2.connect(workletNode, 0, 1);  // input 1 = station 2

        // Connect worklet to output
        workletNode.connect(audioCtx.destination);

        // Send initial tune frequency
        workletNode.port.postMessage({ frequency: parseFloat(tuneSlider.value) });

        // Start sources
        source1.start();
        source2.start();

        isPlaying = true;
        playBtn.textContent = '⏹ STOP';
        playBtn.classList.add('playing');
        statusEl.textContent = 'Tuning...';

    } catch (err) {
        console.error(err);
        statusEl.textContent = 'Error: ' + err.message;
        stopAudio();
    }
}

function stopAudio() {
    if (source1) { try { source1.stop(); } catch(e) {} source1 = null; }
    if (source2) { try { source2.stop(); } catch(e) {} source2 = null; }
    if (workletNode) { workletNode.disconnect(); workletNode = null; }
    if (audioCtx) { audioCtx.close(); audioCtx = null; }

    isPlaying = false;
    playBtn.textContent = '▶ PLAY';
    playBtn.classList.remove('playing');
    statusEl.textContent = 'Stopped';
    led1.classList.remove('on');
    led2.classList.remove('on');
}

// ─── Tuning ────────────────────────────────────────────────────────────────
function updateFrequency(freq) {
    freqDisplay.textContent = freq;
    led1.classList.toggle('on', Math.abs(freq - CARRIER_1) < 500);
    led2.classList.toggle('on', Math.abs(freq - CARRIER_2) < 500);

    if (workletNode) {
        workletNode.port.postMessage({ frequency: freq });
    }
}

// ─── Jump to station frequency ────────────────────────────────────────────
function setStation(freq) {
    tuneSlider.value = freq;
    updateFrequency(freq);
}

tuneSlider.addEventListener('input', () => {
    updateFrequency(parseInt(tuneSlider.value));
});

playBtn.addEventListener('click', startAudio);

// ─── Keyboard shortcut ────────────────────────────────────────────────────
document.addEventListener('keydown', (e) => {
    if (e.key === ' ' || e.key === 'Enter') {
        e.preventDefault();
        startAudio();
    }
    if (e.key === 'ArrowLeft') {
        tuneSlider.value = Math.max(0, parseInt(tuneSlider.value) - 100);
        updateFrequency(parseInt(tuneSlider.value));
    }
    if (e.key === 'ArrowRight') {
        tuneSlider.value = Math.min(20000, parseInt(tuneSlider.value) + 100);
        updateFrequency(parseInt(tuneSlider.value));
    }
});

// ─── Initial state ─────────────────────────────────────────────────────────
updateFrequency(5000);
statusEl.textContent = 'Press PLAY to start';
