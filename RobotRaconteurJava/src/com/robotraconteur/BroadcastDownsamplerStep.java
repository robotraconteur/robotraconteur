package com.robotraconteur;

/**
 * Class for automatic broadcast downsampler stepping.
 *
 * <p>Helper class to automate {@code BroadcastDownsampler} stepping. Calls
 * {@code BroadcastDownsampler.beginStep()} on construction, and
 * {@code BroadcastDownsampler.endStep()} when finalized.</p>
 *
 * <p>Note: In Java, {@code endStep()} is only called when the garbage collector finalizes this
 * object, which may happen late or not at all. For deterministic behavior, call {@code beginStep()}
 * and {@code endStep()} on the downsampler directly.</p>
 */
public class BroadcastDownsamplerStep
{
    /**
     * The downsampler being stepped.
     */
    protected BroadcastDownsampler downsampler;

    /**
     * Construct a BroadcastDownsamplerStep.
     *
     * <p>Calls {@code beginStep()} on the downsampler. Calls {@code endStep()} on the downsampler
     * when finalized.</p>
     *
     * @param downsampler the downsampler to step
     */
    public BroadcastDownsamplerStep(BroadcastDownsampler downsampler)
    {
        this.downsampler = downsampler;
        downsampler.beginStep();
    }

    /**
     * Calls {@code endStep()} on the downsampler. Called by the garbage collector.
     */
    @Override public void finalize()
    {
        downsampler.endStep();
    }
}
