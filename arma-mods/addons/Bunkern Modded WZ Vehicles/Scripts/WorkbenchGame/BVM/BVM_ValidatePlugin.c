#ifdef WORKBENCH
//! Loads every resource of the mod and reports load failures (and the engine's own warnings in the log).
//! Running it also compiles all scripts: if they fail, Workbench logs "SCRIPT    (E)" and this never runs.
//! Command line: -wbModule=ResourceManager -plugin=BVM_ValidatePlugin
//! Template: replace BVM with the mod's class prefix and BunkernVehicleMods with the addon.gproj ID, save as
//! Scripts/WorkbenchGame/BVM/BVM_ValidatePlugin.c (UTF-8 without BOM).
[WorkbenchPluginAttribute(name: "BVM: Validate resources", description: "Loads all BunkernVehicleMods prefabs and configs and reports failures.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF00C)]
class BVM_ValidatePlugin : WorkbenchPlugin
{
	protected ref array<ResourceName> m_aFound = {};

	//------------------------------------------------------------------------------------------------
	protected void OnFound(ResourceName resName, string filePath = "")
	{
		m_aFound.Insert(resName);
	}

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		m_aFound.Clear();
		SearchResourcesFilter filter = new SearchResourcesFilter();
		filter.rootPath = "$BunkernVehicleMods:";
		filter.fileExtensions = {"et", "conf"};
		ResourceDatabase.SearchResources(filter, OnFound);

		int failures;
		foreach (ResourceName res : m_aFound)
		{
			Resource loaded = BaseContainerTools.LoadContainer(res);
			if (!loaded || !loaded.IsValid())
			{
				failures++;
				PrintFormat("[BVM] FAIL %1", res, level: LogLevel.ERROR);
				continue;
			}

			BaseContainer cont = loaded.GetResource().ToBaseContainer();
			PrintFormat("[BVM] OK %1 (%2)", res, cont.GetClassName());
		}

		int own = m_aFound.Count();
		ValidateCoyota();
		PrintFormat("[BVM] validation finished: %1 resources, %2 failures", own, failures);
	}

	//------------------------------------------------------------------------------------------------
	//! Integrity - Coyota Offroad (dependency): every SR5 prefab plus the pre-1.8 S1203 tyre config they all inherit
	//! (our shim at the old path/GUID). Reported separately, not counted as failures of this mod: the DShK / SPG-9
	//! variants also need Integrity - DShK / SPG-9 Kopyo. Broken references show as "Wrong GUID/name" in console.log.
	protected void ValidateCoyota()
	{
		Resource tyre = BaseContainerTools.LoadContainer("{3ADBD25950B59FE8}Prefabs/Vehicles/Wheeled/S1203/VehicleSimulationTire_S1203.conf");
		bool tyreOk = tyre && tyre.IsValid();

		array<ResourceName> found = {};
		m_aFound.Clear();
		SearchResourcesFilter filter = new SearchResourcesFilter();
		filter.rootPath = "$IG_CoyotaOffroad:Prefabs/Vehicles/Wheeled/SR5";
		filter.fileExtensions = {"et"};
		ResourceDatabase.SearchResources(filter, OnFound);
		found.Copy(m_aFound);

		int failures;
		foreach (ResourceName res : found)
		{
			Resource loaded = BaseContainerTools.LoadContainer(res);
			if (!loaded || !loaded.IsValid())
			{
				failures++;
				PrintFormat("[BVM] coyota FAIL %1", res, level: LogLevel.WARNING);
			}
		}

		// SR5 animation graph (our patched SR5.agf overrides Coyota's; 1.8 rejects the original as "invalid")
		Resource graph = Resource.Load("{DB324815377E8895}Assets/Vehicles/Wheeled/Toyota_SR5/workspaces/SR5.agr");
		bool graphOk = graph && graph.IsValid();
		PrintFormat("[BVM] coyota: %1 SR5 prefabs, %2 failed to load, old S1203 tyre config resolves: %3, SR5 anim graph loads: %4", found.Count(), failures, tyreOk, graphOk);
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		Validate();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		Validate();
		// exit by ourselves: a killed Workbench can truncate resourceDatabase.rdb caches (see wb.ps1)
		Workbench.Exit(0);
	}
}
#endif
