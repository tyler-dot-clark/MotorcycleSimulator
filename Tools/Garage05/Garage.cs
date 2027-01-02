using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

internal static class GarageRide
{
    static string Hash(string path)
    {
        using (var file = File.OpenRead(path))
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(file)).Replace("-", "");
    }

    static int Launch(string[] args, StartupFocus focus)
    {
        bool verify = args.Length == 2 && args[1] == "-Verify";
        if ((!verify && args.Length != 1) || !File.Exists(args[0]) ||
            !Path.GetFileName(args[0]).Equals("UnrealEditor.exe", StringComparison.OrdinalIgnoreCase))
            throw new ArgumentException("Use the Garage 05 shortcut with Unreal Editor 5.9.");

        if (!verify) {
            Mutex active;
            if (Mutex.TryOpenExisting(@"Local\MotoPerformanceCheck", out active)) {
                focus.Cancel(); // A queued ride must never pull the player back later.
                using (active) {
                    if (MessageBox.Show("A local check is running. Start the ride automatically when it finishes?", "Flint County", MessageBoxButtons.YesNo) != DialogResult.Yes) return 0;
                    try { active.WaitOne(); } catch (AbandonedMutexException) {}
                    active.ReleaseMutex();
                }
            }
        }
        if (!verify) foreach (var name in new[] { "UnrealEditor", "UnrealEditor-Cmd", "UnrealBuildTool", "MotorcycleSimulator" })
            if (Process.GetProcessesByName(name).Length > 0)
                throw new InvalidOperationException("Close the other Unreal session before riding.");

        string root = Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, @"..\.."));
        string support = Path.Combine(root, @"Saved\Garage05");
        string kit = Path.Combine(support, "Kit-Air");
        string profile = Path.Combine(support, "Player");
        string saved = Path.Combine(profile, "Saved");
        if (!File.Exists(Path.Combine(root, @"Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll")))
            throw new InvalidDataException("Build the Development Editor target before starting.");
        if (Hash(Path.Combine(kit,"Geometry.bin")) != "3A3D2C9437FEF6ACECFEA32C89D13475B45EE86AB308F7AA14E20C0F37831A0F")
            throw new InvalidDataException("MT-07 kit check failed for Geometry.bin. Restore the private r09 kit in Saved/Garage05.");
        if (Hash(Path.Combine(kit,"Access.bin")) != "B1FD3B02EF4D6A05284E02200D2FF10618482348CE0E8F7B92A3E752FB27FF4C")
            throw new InvalidDataException("MT-07 kit check failed for Access.bin. Restore the private r09 kit in Saved/Garage05.");
        if (Hash(Path.Combine(kit,"Rig.json")) != "D4B00103101B490F9D66188622D3703416A887CCC9D8AA3AB26B1ED79D375C52")
            throw new InvalidDataException("MT-07 kit check failed for Rig.json. Restore the private r09 kit in Saved/Garage05.");
        string session = File.ReadAllText(Path.Combine(saved, @"EngineAudio\AudioV2Session.txt")).Trim();
        if (!Regex.IsMatch(session, @"^[0-9-]{1,64}$"))
            throw new InvalidDataException("Check the local MT-07 session.");

        string directory = Path.Combine(root, @"Saved\Expansion03");
        string folder = Path.Combine(directory, "Profile");
        string flags = "\"" + Path.Combine(root, "MotorcycleSimulator.uproject") + "\" /Game/Maps/FlintBend" +
            " -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash" +
            " -game -NoLiveCoding -Garage05 -fullscreen -ResX=1920 -ResY=1080 -MT07AudioV2 -ImpactAudition" +
            " -ExecCmds=\"r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0\"" +
            " -DisablePython -PaddlesParking -PaddlesMargins -RoadSkin=\"" + Path.Combine(folder, "Landing.bin") + "\"" +
            " -MT07Session=" + session + " -SaddleGap=\"" + Path.Combine(folder, "Yard") + "\"" +
            " -UserDir=\"" + profile + "\" -FireTowerDown" +
            " -BoathouseCropTrial -FlintCountyFarm3E -Roadside01 -Vegetation04 -TreeStreakFix -Vegetation05" +
            " -Vegetation06 -CountyDaylight -Lighting01 -Performance01 -Performance02 -Performance021" +
            " -Canopy021 -Steady021 -Travel021 -Dusk021 -Materials01 -LandingFields01" +
            " -Graphics01 -GraphicsPreset=2 -GraphicsRideCap" +
            " -Expansion02 -Roads01 -LivingCounty01 -Lighting02 -LivingCounty011 -LivingData=\"" + Path.Combine(directory, "County") + "\"" +
            " -LivingCounty012 -LivingPower=\"" + Path.Combine(directory, @"Network\Power.txt") + "\"" +
            " -Ranch01 -Expansion03 -GapCombined -ValleyLife -Valley02 -Motion02 -MT07R09 -Miltown -FlintPace" +
            " -TerraceMilk -FieldFit -WestBank01 -Circle02 -Hemingway01 -ScaleHouse01 -Civic01 -Park01 -Access17 -Town02 -Town03" +
            " -ini:Engine:[SystemSettings]:r.AOHistoryDistanceThreshold=3,[SystemSettings]:r.Lumen.DiffuseIndirect.Allow=0,[SystemSettings]:r.Lumen.Reflections.Allow=0";
        string[] required = {
            @"Profile\Yard\MillFinish.bin", @"Profile\Yard\MLRidge.bin", @"Profile\Yard\MillMargin.bin",
            @"Profile\Yard\MillWear.bin", @"Profile\Yard\MillArt.txt", @"Profile\Yard\Roads01.txt",
            @"Profile\Yard\RoadsLot.txt", @"Profile\Yard\RoadsSigns.txt", @"Profile\Yard\RoadsPaint.bin",
            @"Profile\Yard\Expansion.txt", @"Profile\Yard\Surface.json", @"Profile\Yard\Bridges.txt",
            @"Profile\Yard\Culverts.txt", @"Profile\Landing.bin", @"County\County.txt",
            @"Network\Power.txt", @"Network\MillPower.txt", @"Network\TMFeeds.txt",
            @"Network\WBPower.txt", @"Profile\Yard\TMProxy.txt", @"Profile\Yard\TMArt.txt",
            @"Profile\Yard\MillPosts.txt", @"Profile\Yard\MillWoods.txt", @"Ranch\Pilot.json",
            @"Ranch\Pilot.crc", @"Profile\Yard\GapMasks.bin", @"Profile\Yard\Valley.txt",
            @"Profile\Yard\ValleyWoods.bin", @"Profile\Yard\ValleyLand.bin", @"Profile\Yard\ValleyVerge.bin",
            @"Network\ValleyFeeds.txt", @"Profile\Yard\Crops25.bin"
        };
        foreach (string file in required)
            if (!File.Exists(Path.Combine(directory, file)))
                throw new InvalidDataException("Missing circuit input " + file);
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\Reserve.txt")) != "A75F7F78FD9389478CF1C3440F2EFAD26B538A5A21528844913D99DD3F480439") throw new InvalidDataException("Check Hemingway Reserve.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\ScaleContact.bin")) != "F48924739470C07E5F00A95922FA6C3B26D61FE8F380FC82D42E5CD3FC3228E1") throw new InvalidDataException("Check Hemingway ScaleContact.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\ParkSites.txt")) != "F09FA2A0DA355DB19DC8374C662972B1C3258EC67F9600C82FE24A700CA107CB") throw new InvalidDataException("Check Hemingway Sites.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\Access.bin")) != "368D9E0028F89FAE56A8FE9C81952DD6D10FCD64861CDC430531699B2C9B3ACA") throw new InvalidDataException("Check Access.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\AccessTrees.bin")) != "3C375891566F337C3FCBF3AABB25013D971F4EB32BB51AB0E216EC9FA14C5E6E") throw new InvalidDataException("Check AccessTrees.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\AccessReserve.txt")) != "817C60B00D8733275148077F5BDFDEAF3E226DEA5213BC7246394E10BBF0675F") throw new InvalidDataException("Check AccessReserve.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\AccessBeds.bin")) != "559E941B780F3271B407BB8DAD4C7A7B45A5B50106A88724B753C027A165EBDC") throw new InvalidDataException("Check AccessBeds.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town02\Art.txt")) != "39B80F31760354BADB6AEC85C5C000019D7B6B4266DD342EDC6F0EC60EEB6083") throw new InvalidDataException("Check Town 02 Art.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town03\Sites.txt")) != "EB54EB97F0FC7433005FD2356E81598E51599DE3B8FFC91C747D98280D025C6C") throw new InvalidDataException("Check Town 03 Sites.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town03\Mesh.bin")) != "8566BBD19FDF3363F1EEC61BF878C19C40E6323E54BCADCC064C318AC36EE6B8") throw new InvalidDataException("Check Town 03 Mesh.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town02\Trees.bin")) != "168E13B7044C8A0B24D9AFC3E31CAD9123D66DC196E516F56F95534BEF1BE916") throw new InvalidDataException("Check Town 02 Trees.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town03\Paint.bin")) != "3348B3892E174BA4A85B335E30456F439EC15A88FDF9FC833055CCF2C69A36BA") throw new InvalidDataException("Check Town 03 Paint.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town03\UV.bin")) != "A74AF28C3E8A77AA28BDA16360B7FDE3E7A5DE7178A21C3AD8657C4A1C1CD34A") throw new InvalidDataException("Check Town 03 UV.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Network\Town02Power.txt")) != "3B1BCBB031E10B55A85BB9CBB2D9BEA71511986541BF61C6138D03A1627A5055") throw new InvalidDataException("Check Town 02 Power.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town03\Grass.bin")) != "D73F1701CAECBB1CD16CA138D6959B8905B49FAE16A38BF7DA72C7CC9E877BCD") throw new InvalidDataException("Check Town 03 Grass.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\Town03\Reserve.txt")) != "D3056C5759EE5277C09C5E2D3B8BDD2A9C509ADBC0628744240AE1874E0EFAB9") throw new InvalidDataException("Check Town 03 Reserve.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\ParkArt.txt")) != "9C99A3E32479E1435FC4E0785AE35C17DB83E9E1027F0B5B3C1D6446FC87481A") throw new InvalidDataException("Check Hemingway Art.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\Blades.txt")) != "3A97B15A8167080ABF44CC0AC57FCAD23EC6FC937AC27B7C9590C69872B5A8A1") throw new InvalidDataException("Check Hemingway Blades.txt");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Profile\Yard\HR\Paint.bin")) != "2732E7BE9504E01A790C1F4236E79128380BA6A1C09B1085643B9B73B709955B") throw new InvalidDataException("Check Hemingway Paint.bin");
        if (Hash(Path.Combine(root,@"Saved\Expansion03\Network\HRPower.txt")) != "11B89507B8F0141598E7E41549BB9A5B1C763C05AC71397D2B21CD2F08F86363") throw new InvalidDataException("Check Hemingway HRPower.txt");
        foreach (var item in new[] {"Survey.bin","Graphite.jpg","IceFluo.jpg","FC.png"})
            if(!File.Exists(Path.Combine(root,@"Saved\Garage05",item))) throw new InvalidDataException("Missing Garage 05 file " + item);
        if(Hash(Path.Combine(root,@"Saved\Garage05\FC.png"))!="8E76215EF41704B1C9EA86C4C11DAE0F7B80D136B6BD9D15DE93A6A0525B78D8") throw new InvalidDataException("Verify Garage 05 FC.png.");
        if(Hash(Path.Combine(root,@"Saved\Garage05\Graphite.jpg"))!="02AA07C36161BB5BDD6B845E1EB747BAC123BF5183152DBDDE8D4FEB0B4E26E3") throw new InvalidDataException("Verify Garage 05 Graphite.jpg.");
        if(Hash(Path.Combine(root,@"Saved\Garage05\IceFluo.jpg"))!="F27B6465909FE182EA0F2CF6C4628498E4D538C1F0AF1C4620BEA23336AD2A76") throw new InvalidDataException("Verify Garage 05 IceFluo.jpg.");
        if(Hash(Path.Combine(root,@"Saved\Garage05\Survey.bin"))!="25D5C007B899564F8E706052D3E941EE9482F003131F7DF8AEFCF0A003B1A4D8") throw new InvalidDataException("Verify Garage 05 Survey.bin.");
        if (verify)
        {
            File.WriteAllText(Path.Combine(support, "GarageLaunch.txt"), flags);
            return 0;
        }
        return focus.Run(args[0], flags, root);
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
                using (var focus = new StartupFocus(args.Length == 1))
                    return Launch(args, focus);
            }
        }
        catch (Exception e)
        {
            if (args.Length == 2) Console.Error.WriteLine(e.Message); else MessageBox.Show(e.Message, "Flint County", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return 1;
        }
    }
}
