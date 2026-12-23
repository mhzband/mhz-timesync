namespace Mhz.TimeSync.App;

internal sealed record Settings(string Udp = "127.0.0.1:2237", string GpsPort = "Off")
{
    private static string File => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "MHZ", "TimeSync", "settings.txt");
    public static Settings Load()
    {
        try
        {
            var v = System.IO.File.ReadAllLines(File);
            return v.Length >= 2 ? new(v[0], v[1]) : new();
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException) { return new(); }
    }
    public void Save()
    {
        Directory.CreateDirectory(Path.GetDirectoryName(File)!);
        System.IO.File.WriteAllLines(File, [Udp, GpsPort]);
    }
}
