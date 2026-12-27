// Private WinExe built by RideFarm3E.ps1. Only the game receives a writable profile.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

internal static class Farm3ERide
{
    static string Hash(string path)
    {
        using (var file = File.OpenRead(path))
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(file)).Replace("-", "");
    }

    static int Launch(string[] args)
    {
        if (args.Length != 3 || (args[0] != "A" && args[0] != "B") ||
            !File.Exists(args[1]) || Path.GetFileName(args[1]) != "UnrealEditor.exe")
            throw new ArgumentException("Open a Flint County shortcut in Rides.");

        foreach (var name in new[] { "UnrealEditor", "UnrealEditor-Cmd", "UnrealBuildTool", "MotorcycleSimulator" })
            if (Process.GetProcessesByName(name).Length > 0)
                throw new InvalidOperationException("Close the other Unreal session before riding.");

        string lab = AppDomain.CurrentDomain.BaseDirectory;
        string root = Path.GetFullPath(Path.Combine(lab, @"..\.."));
        string profile = Path.Combine(lab, "Sessions",
            args[0] + "-" + DateTime.Now.ToString("yyyyMMdd-HHmmss") + "-" + Guid.NewGuid().ToString("N").Substring(0, 8));
        string saved = Path.Combine(profile, "Saved");
        string manifest = Path.Combine(lab, "Seed.sha256");
        if (Hash(manifest) != args[2] || Directory.Exists(profile))
            throw new InvalidDataException("Check the local Farm 3E comparison setup.");

        // Copy exactly the approved settings, tuning and audio. No previous ride can
        // contribute its own time of day, button layout or saved camera settings.
        foreach (string row in File.ReadAllLines(manifest))
        {
            string item = row.Substring(66);
            if (Path.IsPathRooted(item) || item.Contains(".."))
                throw new InvalidDataException("Unexpected profile entry.");
            string output = Path.Combine(saved, item);
            Directory.CreateDirectory(Path.GetDirectoryName(output));
            File.Copy(Path.Combine(lab, "Seed", item), output);
            if (Hash(output) != row.Substring(0, 64))
                throw new InvalidDataException("The comparison seed changed. Check " + item);
        }
        string session = File.ReadAllText(Path.Combine(saved, @"EngineAudio\AudioV2Session.txt")).Trim();
        if (!Regex.IsMatch(session, @"^[0-9-]{1,64}$"))
            throw new InvalidDataException("Check the local MT-07 session.");

        string flags = "\"" + Path.Combine(root, "MotorcycleSimulator.uproject") + "\" /Game/Maps/FlintBend" +
            " -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash" +
            " -game -NoLiveCoding -SkipTitle -fullscreen -ResX=1920 -ResY=1080 -MT07AudioV2 -ImpactAudition" +
            " -ExecCmds=\"r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0\"" +
            " -DisablePython -PaddlesParking -PaddlesMargins -RoadSkin=\"" + Path.Combine(root, @"Saved\Land12\Turn\Landing.bin") + "\"" +
            " -MT07Session=" + session + " -SaddleGap=\"" + Path.Combine(root, @"Saved\Land11\Yard07") + "\"" +
            " -UserDir=\"" + profile + "\" -FireTowerDown" +
            " -BoathouseCropTrial" + (args[0] == "B" ? " -FlintCountyFarm3E" : "");
        using (var ride = Process.Start(new ProcessStartInfo(args[1], flags) { WorkingDirectory = root, UseShellExecute = false }))
        {
            ride.WaitForExit();
            return ride.ExitCode;
        }
    }

    [STAThread]
    static int Main(string[] args)
    {
        try
        {
            bool first;
            using (var guard = new Mutex(true, @"Local\MotoSimFarm3ERide", out first))
            {
                if (!first) throw new InvalidOperationException("Exit the current ride before starting another.");
                return Launch(args);
            }
        }
        catch (Exception e)
        {
            MessageBox.Show(e.Message, "Flint County", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return 1;
        }
    }
}
