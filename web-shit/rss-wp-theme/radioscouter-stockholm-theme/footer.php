<?php
/**
 * Sidfot (lila)
 *
 * @package RadioScouter
 */

$radioscouter_footer_text = radioscouter_option( 'footer_text' );
$radioscouter_footer_text = $radioscouter_footer_text ? $radioscouter_footer_text : get_bloginfo( 'description' );
$radioscouter_rich_text   = trim( radioscouter_option( 'footer_rich_text' ) );
$radioscouter_email       = radioscouter_option( 'contact_email' );
$radioscouter_location    = radioscouter_option( 'contact_location' );
?>

	<footer id="colophon" class="site-footer">
		<div class="footer-inner container">
			<div class="footer-col footer-about">
				<?php radioscouter_site_logo( 'footer' ); ?>
				<?php if ( $radioscouter_footer_text ) : ?>
					<p><?php echo nl2br( esc_html( $radioscouter_footer_text ) ); ?></p>
				<?php endif; ?>
				<?php radioscouter_social_links(); ?>
			</div>

			<?php if ( '' !== $radioscouter_rich_text ) : ?>
				<div class="footer-col footer-rich-text">
					<?php echo wpautop( wp_kses_post( $radioscouter_rich_text ) ); // phpcs:ignore WordPress.Security.EscapeOutput -- sanerad med wp_kses_post(). ?>
				</div>
			<?php endif; ?>

			<?php if ( has_nav_menu( 'footer' ) ) : ?>
				<nav class="footer-col" aria-label="<?php echo esc_attr( radioscouter_option( 'footer_links_heading' ) ); ?>">
					<?php if ( radioscouter_option( 'footer_links_heading' ) ) : ?>
						<h2 class="footer-heading"><?php echo esc_html( radioscouter_option( 'footer_links_heading' ) ); ?></h2>
					<?php endif; ?>
					<?php
					wp_nav_menu(
						array(
							'theme_location' => 'footer',
							'menu_class'     => 'footer-list',
							'container'      => false,
							'depth'          => 1,
						)
					);
					?>
				</nav>
			<?php endif; ?>

			<?php if ( $radioscouter_email || $radioscouter_location ) : ?>
				<div class="footer-col">
					<?php if ( radioscouter_option( 'footer_contact_heading' ) ) : ?>
						<h2 class="footer-heading"><?php echo esc_html( radioscouter_option( 'footer_contact_heading' ) ); ?></h2>
					<?php endif; ?>
					<ul class="footer-list">
						<?php if ( $radioscouter_email ) : ?>
							<li>
								<?php echo esc_html( radioscouter_option( 'contact_email_label' ) ); ?>
								<a href="<?php echo esc_attr( radioscouter_mailto( $radioscouter_email ) ); ?>"><?php echo antispambot( $radioscouter_email ); // phpcs:ignore WordPress.Security.EscapeOutput -- adressen är sanerad. ?></a>
							</li>
						<?php endif; ?>
						<?php if ( $radioscouter_location ) : ?>
							<li><?php echo nl2br( esc_html( $radioscouter_location ) ); ?></li>
						<?php endif; ?>
					</ul>
				</div>
			<?php endif; ?>
		</div>

		<?php if ( radioscouter_copyright() ) : ?>
			<div class="footer-bottom container">
				<p><?php echo esc_html( radioscouter_copyright() ); ?></p>
			</div>
		<?php endif; ?>
	</footer>
</div><!-- #page -->

<?php wp_footer(); ?>
</body>
</html>
