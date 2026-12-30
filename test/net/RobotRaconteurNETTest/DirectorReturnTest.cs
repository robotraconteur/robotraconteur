using System;
using System.Collections.Generic;
using System.Reflection;
using RobotRaconteur;
using RobotRaconteurNETTest;

// A director method that returns only the native pointer of a C# object leaves the object unreachable, so a garbage
// collection can free the native object before C++ copies the value. The generated SwigDirectorMethod functions must
// return a native copy instead (RR_NET_DIRECTOR_RETURN_COPY in NETTypemaps.i)
static class DirectorReturnTest
{
    const BindingFlags AllDeclared = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance |
                                     BindingFlags.Static | BindingFlags.DeclaredOnly;

    static bool HasNativePointer(Type t)
    {
        return t.IsClass && t.GetMethod("getCPtr", AllDeclared) != null;
    }

    // Names of the methods called by a method, from the call instructions (0x28 and a metadata token)
    static HashSet<string> CalledMethods(MethodInfo m)
    {
        var names = new HashSet<string>();
        byte[] il = m.GetMethodBody().GetILAsByteArray();
        for (int i = 0; i + 4 < il.Length; i++)
        {
            if (il[i] != 0x28)
                continue;
            try
            {
                names.Add(m.Module.ResolveMethod(BitConverter.ToInt32(il, i + 1)).Name);
            }
            catch (Exception)
            {
                // Not a call instruction
            }
        }
        return names;
    }

    public static void Run()
    {
        const string prefix = "SwigDirectorMethod";
        int count = 0;
        var errors = new List<string>();
        foreach (Type director in typeof(MessageElement).Assembly.GetTypes())
        {
            foreach (MethodInfo upcall in director.GetMethods(AllDeclared))
            {
                if (!upcall.Name.StartsWith(prefix))
                    continue;
                foreach (MethodInfo m in director.GetMethods(AllDeclared))
                {
                    // Memory directors are returned by pointer and kept alive by RRObjectHeap
                    if (m.Name != upcall.Name.Substring(prefix.Length) || !HasNativePointer(m.ReturnType) ||
                        m.ReturnType.Name.EndsWith("MemoryDirector"))
                        continue;
                    count++;
                    if (!CalledMethods(upcall).Contains("RobotRaconteur_DirectorReturnCopy_" + m.ReturnType.Name))
                        errors.Add(director.Name + "." + m.Name);
                }
            }
        }
        if (errors.Count > 0)
            throw new Exception("Director methods do not return a native copy: " + String.Join(", ", errors));
        RRAssert.IsTrue(count > 0);
        Console.WriteLine("Checked " + count + " director methods");
    }
}
