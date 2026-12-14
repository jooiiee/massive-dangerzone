#ifdef WORKBENCH
//! Dev tool: prints every entity of a world (layer, name, class, prefab, position and directly set properties)
//! to console.log, so binary (EBIN) worlds can be read.
//! Command line: -wbModule=ResourceManager -plugin=BCO_DumpWorldPlugin -bcoWorld=<{GUID}worlds/...ent>
[WorkbenchPluginAttribute(name: "BCO: Dump world", description: "Prints all entities of a world to the log.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF0CB)]
class BCO_DumpWorldPlugin : WorkbenchPlugin
{
	protected WorldEditorAPI m_Api;

	//------------------------------------------------------------------------------------------------
	protected void Out(int depth, string text)
	{
		string pad;
		for (int i = 0; i < depth; i++)
		{
			pad += " ";
		}
		Print("[BCOD]" + pad + text);
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpVars(BaseContainer cont, int depth)
	{
		for (int i = 0, n = cont.GetNumVars(); i < n; i++)
		{
			string name = cont.GetVarName(i);
			if (name == "components" || name == "coords" || name == "angles" || !cont.IsVariableSetDirectly(name))
				continue;

			DataVarType t = cont.GetDataVarType(i);
			switch (t)
			{
				case DataVarType.OBJECT:
				{
					BaseContainer obj = cont.GetObject(name);
					if (!obj)
					{
						Out(depth, name + " NULL");
						break;
					}
					Out(depth, name + " " + obj.GetClassName() + " \"" + obj.GetName() + "\" : " + Anc(obj) + " {");
					DumpVars(obj, depth + 1);
					Out(depth, "}");
					break;
				}
				case DataVarType.OBJECT_ARRAY:
				{
					BaseContainerList list = cont.GetObjectArray(name);
					Out(depth, name + " [" + list.Count() + "] {");
					for (int j = 0; j < list.Count(); j++)
					{
						BaseContainer item = list.Get(j);
						if (!item)
							continue;
						Out(depth + 1, item.GetClassName() + " \"" + item.GetName() + "\" : " + Anc(item) + " {");
						DumpVars(item, depth + 2);
						Out(depth + 1, "}");
					}
					Out(depth, "}");
					break;
				}
				case DataVarType.STRING_ARRAY:
				case DataVarType.RESOURCE_NAME_ARRAY:
				{
					array<string> sa = {};
					cont.Get(name, sa);
					Out(depth, name + " {");
					foreach (string s : sa)
					{
						Out(depth + 1, "\"" + s + "\"");
					}
					Out(depth, "}");
					break;
				}
				case DataVarType.INTEGER_ARRAY:
				case DataVarType.BOOLEAN_ARRAY:
				{
					array<int> ia = {};
					cont.Get(name, ia);
					string line;
					foreach (int v : ia)
					{
						line += v.ToString() + " ";
					}
					Out(depth, name + " { " + line + "}");
					break;
				}
				case DataVarType.SCALAR_ARRAY:
				{
					array<float> fa = {};
					cont.Get(name, fa);
					string fline;
					foreach (float f : fa)
					{
						fline += f.ToString() + " ";
					}
					Out(depth, name + " { " + fline + "}");
					break;
				}
				case DataVarType.VECTOR3_ARRAY:
				{
					array<vector> va = {};
					cont.Get(name, va);
					Out(depth, name + " [" + va.Count() + " vectors]");
					break;
				}
				case DataVarType.SCALAR:
				{
					float f;
					cont.Get(name, f);
					Out(depth, name + " " + f.ToString());
					break;
				}
				case DataVarType.INTEGER:
				case DataVarType.FLAGS:
				{
					int iv;
					cont.Get(name, iv);
					Out(depth, name + " " + iv.ToString());
					break;
				}
				case DataVarType.BOOLEAN:
				{
					bool b;
					cont.Get(name, b);
					Out(depth, name + " " + b.ToString());
					break;
				}
				case DataVarType.VECTOR3:
				{
					vector vv;
					cont.Get(name, vv);
					Out(depth, name + " " + vv.ToString());
					break;
				}
				case DataVarType.STRING:
				case DataVarType.RESOURCE_NAME:
				{
					string sv;
					cont.Get(name, sv);
					Out(depth, name + " \"" + sv + "\"");
					break;
				}
				default:
				{
					Out(depth, name + " <type " + typename.EnumToString(DataVarType, t) + ">");
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string Anc(BaseContainer cont)
	{
		BaseContainer anc = cont.GetAncestor();
		if (!anc)
			return "-";
		string rn = anc.GetResourceName();
		if (rn.IsEmpty())
			return "(" + anc.GetClassName() + ")";
		return rn;
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpEntity(IEntitySource src, int depth)
	{
		vector pos;
		src.Get("coords", pos);
		string layer = m_Api.GetSubsceneLayerPath(src.GetSubScene(), src.GetLayerID());
		Out(depth, "ENT " + src.GetClassName() + " \"" + src.GetName() + "\" : " + Anc(src) + " @" + pos.ToString() + " L=" + layer + " S=" + src.GetSubScene() + " {");
		DumpVars(src, depth + 1);
		for (int c = 0, cn = src.GetComponentCount(); c < cn; c++)
		{
			IEntityComponentSource comp = src.GetComponent(c);
			bool anySet;
			for (int v = 0, vn = comp.GetNumVars(); v < vn; v++)
			{
				if (comp.IsVariableSetDirectly(comp.GetVarName(v)))
				{
					anySet = true;
					break;
				}
			}
			if (!anySet)
				continue;
			Out(depth + 1, "COMP " + comp.GetClassName() + " \"" + comp.GetName() + "\" {");
			DumpVars(comp, depth + 2);
			Out(depth + 1, "}");
		}
		for (int k = 0, kn = src.GetNumChildren(); k < kn; k++)
		{
			IEntitySource child = IEntitySource.Cast(src.GetChild(k));
			if (child)
				DumpEntity(child, depth + 1);
		}
		Out(depth, "}");
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		string world;
		rm.GetCmdLine("-bcoWorld", world);
		Print("[BCOD] dumping " + world);

		Workbench.OpenModule(WorldEditor);
		WorldEditor we = Workbench.GetModule(WorldEditor);
		if (!we.SetOpenedResource(world))
		{
			Print("[BCOD] cannot open world", LogLevel.ERROR);
			Print("[BCOD] dump finished");
			Workbench.Exit(1);
			return;
		}

		Sleep(2000);
		m_Api = we.GetApi();
		int subScenes = m_Api.GetNumSubScenes();
		// subscene 0 is the terrain world (tens of thousands of entities); dump only the scenario subscenes
		for (int s = 1; s < subScenes; s++)
		{
			int count = m_Api.GetEntityCount(s);
			Print("[BCOD] subscene " + s + ": " + count + " entities");
			for (int i = 0; i < count; i++)
			{
				IEntitySource src = m_Api.GetEntity(s, i);
				if (src && !src.GetParent())
					DumpEntity(src, 0);
			}
		}

		Print("[BCOD] dump finished");
		// exit cleanly: killing Workbench while it saves resourceDatabase.rdb truncates the cache file
		Workbench.Exit(0);
	}
}
#endif
