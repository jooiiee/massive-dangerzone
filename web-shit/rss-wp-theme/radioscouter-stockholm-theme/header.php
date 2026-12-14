<?php
/**
 * Sidhuvud: lila på alla sidor, med logotyp och meny.
 *
 * Menypunkter med CSS-klassen "knapp" visas som knappar.
 *
 * @package RadioScouter
 */

?>
<!doctype html>
<html <?php language_attributes(); ?> class="no-js">
<head>
	<meta charset="<?php bloginfo( 'charset' ); ?>">
	<meta name="viewport" content="width=device-width, initial-scale=1">
	<link rel="profile" href="https://gmpg.org/xfn/11">
	<?php wp_head(); ?>
</head>

<body <?php body_class(); ?>>
<?php wp_body_open(); ?>

<div id="page" class="site">
	<a class="skip-link screen-reader-text" href="#primary"><?php echo esc_html( radioscouter_option( 'skip_link_label' ) ); ?></a>

	<header id="masthead" class="site-header">
		<div class="header-inner container">
			<div class="site-branding">
				<?php radioscouter_site_logo( 'header' ); ?>
			</div>

			<?php radioscouter_language_link(); ?>

			<button class="menu-toggle" type="button" aria-controls="site-navigation" aria-expanded="false" aria-label="<?php esc_attr_e( 'Meny', 'radioscouter' ); ?>">
				<span class="menu-toggle-icon" aria-hidden="true"></span>
			</button>

			<nav id="site-navigation" class="primary-navigation" aria-label="<?php esc_attr_e( 'Meny', 'radioscouter' ); ?>">
				<?php
				wp_nav_menu(
					array(
						'theme_location' => 'primary',
						'menu_id'        => 'primary-menu',
						'menu_class'     => 'menu',
						'container'      => false,
						'depth'          => 2,
						'fallback_cb'    => 'wp_page_menu',
					)
				);
				?>
			</nav>
		</div>
	</header>
