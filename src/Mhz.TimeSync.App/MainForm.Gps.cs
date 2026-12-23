using System.Diagnostics;
using System.IO.Ports;
using System.Net;
using System.Net.Sockets;
using Mhz.TimeSync.Core;

namespace Mhz.TimeSync.App;

public sealed partial class MainForm
{
    private const string Off = "Off", Wifi = "Wi-Fi 192.168.4.1";
    private readonly GpsBox gps = new();
    private readonly ComboBox gpsPort = new() { Width = 150, DropDownStyle = ComboBoxStyle.DropDownList };
    private readonly ComboBox udpInput = new() { Width = 140 };
    private readonly Button applyLinks = new() { Text = "Apply", AutoSize = true };
    private readonly Label gpsStatus = new() { AutoSize = true, Margin = new(8, 7, 0, 0) };
    private Settings settings = Settings.Load();
    private SerialPort? serial;
    private NtpResult? boxNtp;
    private CancellationTokenSource? listening;
    private bool probingBox;
    private long lastSerialTry = -1000000;
    private string gpsError = "";

    private Control BuildLinkRow()
    {
        var row = new FlowLayoutPanel { Dock = DockStyle.Fill, WrapContents = false };
        udpInput.Items.AddRange(["127.0.0.1:2237", "224.0.0.1:2237", "off"]);
        udpInput.Text = settings.Udp;
        FillPorts();
        gpsPort.DropDown += (_, _) => FillPorts(); // Lists names only; no port is opened here.
        applyLinks.Click += (_, _) => ApplyLinks();
        row.Controls.AddRange([new Label { Text = "GPS box:", AutoSize = true, Margin = new(0, 7, 0, 0) }, gpsPort,
            new Label { Text = "WSJT-X/JTDX UDP:", AutoSize = true, Margin = new(8, 7, 0, 0) }, udpInput, applyLinks, gpsStatus]);
        return row;
    }
    private void FillPorts()
    {
        string current = gpsPort.SelectedItem as string ?? settings.GpsPort;
        gpsPort.Items.Clear();
        gpsPort.Items.AddRange([Off, Wifi]);
        gpsPort.Items.AddRange(SerialPort.GetPortNames().Distinct().Order().ToArray<object>());
        gpsPort.SelectedItem = gpsPort.Items.Contains(current) ? current : Off;
    }
    private void ApplyLinks()
    {
        settings = new(udpInput.Text.Trim(), gpsPort.SelectedItem as string ?? Off);
        try { settings.Save(); }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException) { Log($"Settings not saved: {ex.Message}"); }
        auto.Checked = false;
        CloseGps(); StartListener(); OpenGps(); RefreshView();
    }
    private void CloseGps()
    {
        var old = serial; serial = null; boxNtp = null; gpsError = ""; gps.Clear(); lastSerialTry = -1000000;
        if (old is not null) _ = Task.Run(old.Dispose); // Closing while the reader waits can block the UI.
    }
    // Opens only the port the user picked, so radio CAT ports are left alone.
    private void OpenGps()
    {
        if (serial is not null || settings.GpsPort is Off or Wifi || shutdown.IsCancellationRequested) return;
        if (Environment.TickCount64 - lastSerialTry < 5000) return;
        lastSerialTry = Environment.TickCount64;
        var port = new SerialPort(settings.GpsPort, 9600) { DtrEnable = false, RtsEnable = false, NewLine = "\n" };
        try
        {
            port.Open(); serial = port; gpsError = ""; gps.Clear();
            Log($"GPS box on {port.PortName}.");
            new Thread(() => ReadGps(port)) { IsBackground = true }.Start();
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or ArgumentException or InvalidOperationException)
        {
            port.Dispose();
            if (gpsError != ex.Message) Log($"Cannot open {settings.GpsPort}: {ex.Message}");
            gpsError = ex.Message;
        }
    }
    // Polls instead of blocking in ReadLine: on some PCs Windows aborts the pending read
    // ("The I/O operation has been aborted") although the port itself keeps working.
    private void ReadGps(SerialPort port)
    {
        var buffer = new System.Text.StringBuilder();
        int failures = 0;
        bool announced = false;
        while (serial == port && port.IsOpen)
        {
            try
            {
                if (port.BytesToRead == 0) { Thread.Sleep(5); continue; }
                buffer.Append(port.ReadExisting());
                DateTime received = DateTime.UtcNow; long now = Environment.TickCount64;
                failures = 0;
                string all = buffer.ToString();
                int end = all.LastIndexOf('\n');
                if (end < 0) { if (buffer.Length > 512) buffer.Clear(); continue; }
                buffer.Remove(0, end + 1);
                // Only the newest complete line is fresh; older ones waited in the buffer.
                string text = all[(all.LastIndexOf('\n', Math.Max(0, end - 1), Math.Max(0, end)) + 1)..end];
                var line = GpsBox.Parse(text);
                if (line is null) continue;
                bool first = !announced; announced = true;
                BeginInvoke(() =>
                {
                    if (serial != port) return;
                    if (first) Log($"GPS box: receiving data ({line.Satellites} satellites).");
                    // A step between reading and handling would poison the sample.
                    if (correcting || now < blockedUntil) return;
                    DetectClockStep();
                    gps.Add(line, text.Length + 1, received, now);
                });
            }
            catch (Exception ex) when (ex is IOException or InvalidOperationException or OperationCanceledException or UnauthorizedAccessException or TimeoutException)
            {
                if (serial != port || IsDisposed || !IsHandleCreated) return;
                if (++failures < 20) { Thread.Sleep(200); continue; }
                try { BeginInvoke(() => { if (serial == port) { Log($"GPS box disconnected: {ex.GetType().Name}: {ex.Message}"); CloseGps(); lastSerialTry = Environment.TickCount64; } }); }
                catch (InvalidOperationException) { }
                return;
            }
        }
    }
    private async Task ProbeBox()
    {
        if (probingBox || correcting || confirming || settings.GpsPort != Wifi || shutdown.IsCancellationRequested) return;
        probingBox = true;
        try
        {
            var result = await new NtpClient().QueryAsync(_ => { }, shutdown.Token, "192.168.4.1");
            if (settings.GpsPort == Wifi && !correcting) boxNtp = result;
            gpsError = "";
        }
        catch (OperationCanceledException) { }
        catch (IOException) { boxNtp = null; gpsError = "no answer from 192.168.4.1 (join its Wi-Fi; wait for READY)"; }
        finally { probingBox = false; }
    }
    private (bool Ready, double Delta, string Source) GpsChoice()
    {
        long now = Environment.TickCount64;
        if (settings.GpsPort == Wifi)
            return boxNtp is not null && now - boxNtp.MeasuredAt < 30000 ? (true, boxNtp.Correction, "GPS box · Wi-Fi NTP") : (false, 0, "GPS box · waiting");
        var e = gps.Get(now);
        return (e.Ready, e.Correction, $"GPS box · USB {settings.GpsPort}");
    }
    // Internet NTP is an independent check on the box (for example a wrong RMC offset).
    private bool GpsDisagrees(double delta) =>
        ntp is not null && Environment.TickCount64 - ntp.MeasuredAt < 60000 && Math.Abs(delta - ntp.Correction) > .5;
    private string GpsSummary()
    {
        if (settings.GpsPort == Off) return "not used";
        var c = GpsChoice();
        if (c.Ready) return GpsDisagrees(c.Delta) ? $"DISAGREES with NTP by {c.Delta - ntp!.Correction:+0.0;-0.0}s" : $"ready {c.Delta:+0.000;-0.000;0.000}s";
        if (gpsError.Length > 0) return gpsError;
        if (settings.GpsPort == Wifi) return "waiting";
        var e = gps.Get(Environment.TickCount64);
        return e.Satellites == 0 && e.Samples == 0 ? $"waiting for data from {settings.GpsPort}" : $"waiting for PPS lock (sat {e.Satellites})";
    }
    // Without WSJT-X status the TX state is unknown, so never auto-step while it is running.
    private static bool DigitalAppRunning()
    {
        foreach (string name in new[] { "wsjtx", "jtdx" })
        {
            var found = Process.GetProcessesByName(name);
            foreach (var p in found) p.Dispose();
            if (found.Length > 0) return true;
        }
        return false;
    }
    private void StartListener()
    {
        listening?.Cancel(); listener?.Dispose(); listener = null;
        client = null; status = null; lastPacket = lastStatus = -1000000; bindError = ""; ResetSamples();
        if (settings.Udp.Equals("off", StringComparison.OrdinalIgnoreCase)) { bindError = "UDP off"; return; }
        if (!IPEndPoint.TryParse(settings.Udp, out var end) || end.Port == 0 || end.AddressFamily != AddressFamily.InterNetwork)
        { bindError = "Invalid UDP address"; Log($"{bindError}: use for example 127.0.0.1:2237"); return; }
        byte first = end.Address.GetAddressBytes()[0];
        bool multicast = first is >= 224 and <= 239;
        var udp = new UdpClient(AddressFamily.InterNetwork);
        try
        {
            if (multicast)
            {
                // Shared with GridTracker, JTAlert and others that join the same group.
                udp.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
                udp.Client.Bind(new IPEndPoint(IPAddress.Any, end.Port));
                udp.JoinMulticastGroup(end.Address, IPAddress.Loopback);
            }
            else
            {
                udp.Client.ExclusiveAddressUse = true;
                udp.Client.Bind(end);
            }
        }
        catch (SocketException ex)
        {
            udp.Dispose(); bindError = $"Port {end.Port} is used by another program";
            Log($"{bindError}: {ex.Message}. It is left alone; GPS box and NTP still work. To share, set 224.0.0.1:{end.Port} here and in WSJT-X/JTDX.");
            return;
        }
        listener = udp; listening = CancellationTokenSource.CreateLinkedTokenSource(shutdown.Token);
        Log($"Listening on {end}{(multicast ? " (shared multicast)" : "")}; nothing is sent to the radio software.");
        _ = Listen(udp, listening.Token);
    }
}
