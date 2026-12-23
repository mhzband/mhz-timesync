using System.Globalization;

namespace Mhz.TimeSync.Core;

public record GpsLine(bool Uart, long UtcMicros, bool Ready, int Satellites);
public record GpsEstimate(bool Ready, double Correction, double Spread, int Samples, int Satellites);

// Reads "$MHZT,1,link,unix_us,ready,sat*CS" from the MHZ GPS TimeSync box.
public sealed class GpsBox
{
    private readonly List<(long At, double Offset)> samples = [];
    private long lastLine = -1000000;
    private int satellites;

    public static GpsLine? Parse(string text)
    {
        text = text.Trim();
        int star = text.LastIndexOf('*');
        if (!text.StartsWith("$MHZT,", StringComparison.Ordinal) || star < 0 || text.Length != star + 3) return null;
        byte sum = 0;
        for (int i = 1; i < star; i++) sum ^= (byte)text[i];
        if (!byte.TryParse(text.AsSpan(star + 1), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte expected) || sum != expected) return null;
        var f = text[..star].Split(',');
        if (f.Length != 6 || f[1] != "1" || f[2] is not ("0" or "1") || f[4] is not ("0" or "1") ||
            !long.TryParse(f[3], NumberStyles.None, CultureInfo.InvariantCulture, out long us) ||
            !int.TryParse(f[5], NumberStyles.None, CultureInfo.InvariantCulture, out int sat)) return null;
        bool ready = f[4] == "1";
        // Years 2020-2037, the same range the firmware accepts.
        if (ready && us is < 1577836800000000 or > 2145916800000000) return null;
        return new(f[2] == "1", us, ready, sat);
    }

    public void Clear() { samples.Clear(); lastLine = -1000000; satellites = 0; }

    public void Add(GpsLine line, int length, DateTime received, long now)
    {
        lastLine = now; satellites = line.Satellites;
        if (!line.Ready) { samples.Clear(); return; }
        // At 9600 baud each character takes 10 bit times; native USB is treated as immediate.
        double transit = line.Uart ? length * 10 / 9600.0 : 0;
        double offset = (line.UtcMicros - (received - DateTime.UnixEpoch).Ticks / 10) / 1e6 + transit;
        samples.Add((now, offset));
        if (samples.Count > 10) samples.RemoveAt(0);
    }

    public GpsEstimate Get(long now)
    {
        samples.RemoveAll(s => now - s.At > 15000);
        if (samples.Count == 0 || now - lastLine > 3000) return new(false, 0, 0, samples.Count, satellites);
        double median = Consensus.Median(samples.Select(s => s.Offset));
        // Spread of the middle samples, so one late delivery does not block the estimate.
        var sorted = samples.Select(s => s.Offset).Order().ToArray();
        int trim = sorted.Length / 5;
        double spread = sorted[^(1 + trim)] - sorted[trim];
        return new(sorted.Length >= 5 && spread <= .15 && Math.Abs(median) <= 300, median, spread, sorted.Length, satellites);
    }
}
