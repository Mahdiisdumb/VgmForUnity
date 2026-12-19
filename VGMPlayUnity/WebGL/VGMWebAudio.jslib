mergeInto(LibraryManager.library, {
    $VGMWebAudioContext: {
        context: null,
        processor: null,
        player: 0,
        gain: 1.0,
        bufferPointer: 0,
        bufferSamples: 0,
        resumeHookInstalled: false,

        resume: function () {
            var state = VGMWebAudioContext.context;
            if (state && state.state === "suspended") {
                var promise = state.resume();
                if (promise && promise.catch) promise.catch(function () {});
            }
        },

        installResumeHooks: function () {
            if (VGMWebAudioContext.resumeHookInstalled) return;
            VGMWebAudioContext.resumeHookInstalled = true;
            var wake = function () { VGMWebAudioContext.resume(); };
            document.addEventListener("pointerdown", wake, true);
            document.addEventListener("touchend", wake, true);
            document.addEventListener("keydown", wake, true);
        }
    },

    VGMWebAudio_Init__deps: ["$VGMWebAudioContext"],
    VGMWebAudio_Init: function (requestedRate) {
        var state = VGMWebAudioContext;
        if (!state.context) {
            var AudioContextType = window.AudioContext || window.webkitAudioContext;
            if (!AudioContextType) return 0;
            try {
                state.context = new AudioContextType({ sampleRate: requestedRate });
            } catch (e) {
                try { state.context = new AudioContextType(); }
                catch (ignored) { return 0; }
            }
            state.installResumeHooks();
        }
        return state.context.sampleRate | 0;
    },

    VGMWebAudio_Start__deps: ["$VGMWebAudioContext", "_malloc", "_free", "_VGM_Render"],
    VGMWebAudio_Start: function (player, gain) {
        var state = VGMWebAudioContext;
        if (!state.context || !player) return 0;

        if (state.processor) {
            try { state.processor.disconnect(); } catch (e) {}
            state.processor.onaudioprocess = null;
            state.processor = null;
        }
        if (state.bufferPointer) {
            _free(state.bufferPointer);
            state.bufferPointer = 0;
            state.bufferSamples = 0;
        }

        state.player = player;
        state.gain = gain;
        var processor;
        try {
            processor = state.context.createScriptProcessor(2048, 0, 2);
        } catch (e) {
            state.player = 0;
            return 0;
        }

        processor.onaudioprocess = function (event) {
            var activePlayer = state.player;
            var left = event.outputBuffer.getChannelData(0);
            var right = event.outputBuffer.getChannelData(1);
            var frames = left.length;
            for (var clearIndex = 0; clearIndex < frames; clearIndex++) {
                left[clearIndex] = 0;
                right[clearIndex] = 0;
            }
            if (!activePlayer) return;

            var requiredSamples = frames * 2;
            if (!state.bufferPointer || state.bufferSamples < requiredSamples) {
                if (state.bufferPointer) _free(state.bufferPointer);
                state.bufferPointer = _malloc(requiredSamples * 4);
                state.bufferSamples = state.bufferPointer ? requiredSamples : 0;
            }
            if (!state.bufferPointer) return;

            var rendered = _VGM_Render(activePlayer, state.bufferPointer, frames) | 0;
            if (rendered <= 0) return;
            var pcm = HEAPF32.subarray(state.bufferPointer >> 2,
                                       (state.bufferPointer >> 2) + rendered * 2);
            var outputFrames = Math.min(rendered, frames);
            var outputGain = state.gain;
            for (var i = 0; i < outputFrames; i++) {
                var l = pcm[i * 2] * outputGain;
                var r = pcm[i * 2 + 1] * outputGain;
                left[i] = Math.max(-1, Math.min(1, l));
                right[i] = Math.max(-1, Math.min(1, r));
            }
        };

        state.processor = processor;
        processor.connect(state.context.destination);
        state.resume();
        return 1;
    },

    VGMWebAudio_Stop__deps: ["$VGMWebAudioContext", "_free"],
    VGMWebAudio_Stop: function () {
        var state = VGMWebAudioContext;
        state.player = 0;
        if (state.processor) {
            try { state.processor.disconnect(); } catch (e) {}
            state.processor.onaudioprocess = null;
            state.processor = null;
        }
        if (state.bufferPointer) {
            _free(state.bufferPointer);
            state.bufferPointer = 0;
            state.bufferSamples = 0;
        }
    }
});
