void FDrive::audio()
{
    int count = FMath::Clamp((3500 - synth->GetAvailableAudioByteCount() / 2), 0, 3500);
    if (s.gear != lastGear)
    {
        if (car && abs(s.speed) > 6 && s.gear > lastGear)
            shift = 1;
        lastGear = s.gear;
    }
    if (count < 256)
        return;
    TArray<int16> samples;
    samples.SetNumUninitialized(count);
    double speed = abs(s.speed), load = screen == Open ? throttle : 0;
    double rev = car ? FMath::Clamp(.16 + (speed - FMath::Max(0, s.gear - 1) * 9.7) / 18. + load * .075, .15, 1.)
                     : Sat(speed / 62);
    if (clutch && trans == 2)
        rev = .15 + .85 * load;
    double gain = screen == Open ? 1. : .25;
    double skid = (s.drifting ? .13 : hand ? .076 : brake > .3 ? .02 : 0.) * Sat(speed / 10);
    int len = station ? tracks[station - 1].Num() / 2 : 0;
    const int16* song = len ? (const int16*)tracks[station - 1].GetData() : nullptr;
    for (int i = 0; i < count; i++)
    {
        constexpr double h = 2 * PI / 32000.;
        seed = seed * 1664525u + 1013904223u;
        double white = (double(seed) / 2147483648. - 1.);
        noise += .14 * (white - noise);
        shift *= .99948;
        induction += .00042 * (load - induction);
        rpm += (rev - rpm) * .00089;
        phase += h * (car ? FMath::Max(45., rpm * 374) : 36 + rpm * 807);
        bass += h * (car ? 22 + rpm * 101 : 29 + rpm * 162);
        whine += h * (1310 + 130 * sin(phase * .025));
        beat += h * 347;
        double sound = 0;
        if (car)
        {
            // Three firing pulses per crank revolution, a slower resonant layer,
            // an air intake whistle and short interruptions during upshifts.
            double pulse = phase + .079 * sin(phase / 3.) + .095 * noise;
            double exhaust = sin(pulse) + sin(pulse * 2) * .42 + sin(pulse * 3) * .25 + sin(pulse * .5) * .44 +
                             .23 * sin(pulse * 1.5);
            double burn = .161 * tanh((exhaust + noise * .38) * (.43 + 1.94 * induction)) + .055 * sin(phase / 3.) +
                          .018 * sin(phase * 5) * induction;
            sound = burn * (1 - .78 * shift) + shift * (.24 * noise + .08 * sin(bass));
            sound += .016 * sin(phase * 4.3) * rpm * induction + .11 * noise * FMath::Max(0., induction - load);
        }
        else
            sound = (sin(phase) + .22 * sin(phase * 2.02) + .55 * sin(phase * .503)) *
                        (.004 + .067 * induction + .036 * rpm) +
                    .042 * sin(bass) * rpm + .026 * sin(phase * 1.49) * brake * rpm;
        sound = gain *
                (sound + skid * (sin(whine + noise) * .7 + white * .5) + (.012 + wet * .085 + speed * .0043) * noise +
                 (.23 * whoosh + .32 * shake) * white + (.17 * s.boost + .11 * (s.air > 0)) * noise);
        sound += .15 * (sin(beat * 1.05) + sin(beat * 1.32)) * Sat(honk * 22);
        sound += .08 * sin(beat * (ping > .24 ? 2.54 : 1.89)) * Sat(ping * 9);
        if (song)
        {
            sound += song[musicPos % len] / 32768. * (screen == Open ? .245 : .38);
            musicPos = (musicPos + 1) % len;
        }
        samples[i] = muted ? 0 : int16(FMath::Clamp(sound, -.99, .99) * 31800);
    }
    synth->QueueAudio((uint8*)samples.GetData(), count * 2);
}
