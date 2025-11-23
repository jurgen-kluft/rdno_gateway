package rdno_gateway

import (
	denv "github.com/jurgen-kluft/ccode/denv"
	rdno_espnow "github.com/jurgen-kluft/rdno_espnow/package"
	rdno_wifi "github.com/jurgen-kluft/rdno_wifi/package"
)

const (
	repo_path = "github.com\\jurgen-kluft"
	repo_name = "rdno_gateway"
)

func GetPackage() *denv.Package {
	espnowpkg := rdno_espnow.GetPackage()
	wifipkg := rdno_wifi.GetPackage()

	mainpkg := denv.NewPackage(repo_path, repo_name)
	mainpkg.AddPackage(espnowpkg)
	mainpkg.AddPackage(wifipkg)

	// Setup the main application
	mainapp := denv.SetupCppAppProjectForArduinoEsp32(mainpkg, repo_name, "main")
	mainapp.AddDependencies(espnowpkg.GetMainLib())
	mainapp.AddDependencies(wifipkg.GetMainLib())

	mainpkg.AddMainApp(mainapp)

	return mainpkg
}
