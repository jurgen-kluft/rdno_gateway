package rdno_gateway

import (
	denv "github.com/jurgen-kluft/ccode/denv"
	rdno_espnow "github.com/jurgen-kluft/rdno_espnow/package"
)

const (
	repo_path = "github.com\\jurgen-kluft"
	repo_name = "rdno_gateway"
)

func GetPackage() *denv.Package {
	espnowpkg := rdno_espnow.GetPackage()

	mainpkg := denv.NewPackage(repo_path, repo_name)
	mainpkg.AddPackage(espnowpkg)

	// Setup the main application
	gateway := denv.SetupCppAppProject(mainpkg, "gateway", "main")
	gateway.AddDependencies(espnowpkg.GetMainLib())

	mainpkg.AddMainApp(gateway)

	return mainpkg
}
